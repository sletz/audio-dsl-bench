// One benchmark binary per DSP: onda AOT objects, Faust C++ classes, the Faust LLVM JIT, Cmajor (generated C++
// and its LLVM JIT), YUP's YDSP JIT, a hand-written C++ port and a Flow port (C from flowc), measured by the same
// loop, on the same input, interleaved.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <map>
#include <memory>
#include <new>
#include <string>
#include <utility>
#include <vector>
#ifdef __APPLE__
#include <pthread.h>
#include <sys/qos.h>
#endif
#if defined(__linux__) && defined(__x86_64__)
#include <xmmintrin.h>
#endif

#include <faust/dsp/dsp.h>
#include <faust/dsp/llvm-dsp.h>
#include <faust/gui/PathBuilder.h>
#include <faust/gui/UI.h>
#include <faust/gui/meta.h>

#include "ext_dsp.h"     // Cmajor and YDSP engines behind the Faust dsp interface
#include "onda_processor_abi.h"
#include "ydsp_engine.h"
#ifdef CMAJ_SRC
#include "cmaj_jit.h"
#endif
#ifndef BENCH_GENERATED_ENGINES
#include "onda_meta.h"
#endif

static_assert(ONDA_PROCESSOR_ABI_VERSION == 7, "benchmark requires Onda processor ABI 7");

static const int BS = 256;  // also given to the Cmajor C++ generator (build.sh)
static const int SR = 48000;
static const int NCH = 16;  // input and output channels provided to every engine

#ifndef BENCH_GENERATED_ENGINES
extern "C" decltype(onda_processor_init) onda_init_strict, onda_init_fast;
extern "C" decltype(onda_process) onda_process_strict, onda_process_fast;
dsp* make_faust_scal_strict();
dsp* make_faust_scal_fast();
dsp* make_faust_vec_strict();
dsp* make_faust_vec_fast();
dsp* make_faust_vecacc_fast();
dsp* make_faust_ocpp_strict();
dsp* make_faust_ocpp_fast();
dsp* make_faust_best_fast();
dsp* make_faust_ocpp48_strict();
dsp* make_faust_best48_fast();
dsp* make_faust_ocpp_nost_strict();  // ocpp with -nost -nomc: the witness of the parameter-motion passes
dsp* make_faust_ocpp_nost_fast();
dsp* make_cmaj_cpp_strict();  // nullptr when the program has no Cmajor port (dsp/NAME.cmajor)
dsp* make_cmaj_cpp_fast();
dsp* make_cxx_strict();  // nullptr when the program has no hand-written C++ port (dsp/NAME.cpp)
dsp* make_cxx_fast();
dsp* make_flow_strict();  // nullptr when the program has no Flow port (dsp/NAME.flow)
dsp* make_flow_fast();
dsp* make_flow_mlir();  // nullptr too without mlir-opt
#endif

#ifdef CMAJ_SRC
static dsp* make_cmaj_jit(int opt) {
    if (!*CMAJ_SRC) return nullptr;
    int nin = 0, nout = 0;
    void* e = cmajjit_create(CMAJ_SRC, opt, SR, BS, &nin, &nout);
    if (!e) return nullptr;
    auto* d = new c_api_dsp(e, nin, nout, cmajjit_reset, cmajjit_process, cmajjit_destroy);
    d->fParam = cmajjit_param;
    d->fSet = cmajjit_set;
    return d;
}
#endif

static dsp* make_ydsp(int fastMath) {
    if (!*YDSP_SRC) return nullptr;
    int nin = 0, nout = 0;
    void* e = ydsp_create(YDSP_SRC, fastMath, SR, BS, &nin, &nout);
    if (!e) return nullptr;
    auto* d = new c_api_dsp(e, nin, nout, ydsp_reset, ydsp_process, ydsp_destroy);
    d->fParam = ydsp_param;
    d->fSet = ydsp_set;
    return d;
}

struct InputPorts {
    float* audio[NCH];
    const void* onda[NCH];
};

struct OutputPorts {
    float* audio[NCH];
    void* onda[NCH];
};

// Parameters in motion (BENCH_MOTION). Without it, the controls keep their default values, as in the two
// main passes. With it, every engine runs, plus ocpp-nost, and the controls of dsp/NAME.params (the sliders and
// numerical entries of the Faust program) follow the same trajectory in every engine:
//   static  nothing moves (the best case of the settled regime and of the call memo);
//   steps   each control is moved by 5 % of its range for STEP_T blocks, then back, every 2 STEP_T blocks;
//   moving  each control follows a raised cosine of the same amplitude and period MOVE_P blocks, updated
//           before every block: the smoothers never settle.
// Buttons and check boxes stay at their default value. The trajectory is a function of the number of blocks
// computed since init(), so that every engine sees the same values at the same block. Before each block, an
// engine receives the controls whose value changed since the last block, as a host sends them: the Faust
// engines in their zones, onda in its parameter block, Cmajor as input events, YDSP as parameters, the C++ and
// Flow ports through assignments generated from the .params file, then one call of their update() when a
// control needs it. These calls are inside the timed region: they are the control-rate work of each engine.
enum class Motion { none, fixed, steps, moving };
static Motion motion = Motion::none;
static const long STEP_T = 188;  // 188 blocks of 256 samples at 48 kHz: 1.003 s
static const long MOVE_P = 375;  // 2.0 s

static double motion_fraction(long block) {  // 0 at the default value, 1 at the default value + delta
    switch (motion) {
        case Motion::steps: return (block / STEP_T) % 2 ? 1.0 : 0.0;
        case Motion::moving: return 0.5 - 0.5 * cos(2 * M_PI * double(block % MOVE_P) / MOVE_P);
        default: return 0.0;
    }
}

// A control of dsp/NAME.params, with the default value and range of the Faust slider at its address.
struct Control {
    std::string key, faust, onda;
    double init = 0, lo = 0, hi = 0, step = 0;
    // the value at `block`: default + f * delta, delta = 5 % of the range towards the side that has room,
    // rounded to the step of the control
    float value(long block) const {
        double f = motion_fraction(block);
        double delta = 0.05 * (hi - lo);
        if (init + delta > hi) delta = -delta;
        double v = init + f * delta;
        if (step > 0) v = lo + std::round((v - lo) / step) * step;
        return float(std::min(hi, std::max(lo, v)));
    }
};
static std::vector<Control> controls;  // read by main() with BENCH_MOTION

// The sliders and numerical entries of a Faust dsp by address (the address of MapUI and of the JSON UI).
struct ControlsUI : UI, PathBuilder {
    struct Slider { FAUSTFLOAT* zone; double init, lo, hi, step; };
    std::map<std::string, Slider> sliders;
    void add(const char* label, FAUSTFLOAT* z, FAUSTFLOAT init, FAUSTFLOAT lo, FAUSTFLOAT hi, FAUSTFLOAT step) {
        if (hi > lo) sliders[buildPath(label)] = {z, init, lo, hi, step};
    }
    void openTabBox(const char* l) override { pushLabel(l); }
    void openHorizontalBox(const char* l) override { pushLabel(l); }
    void openVerticalBox(const char* l) override { pushLabel(l); }
    void closeBox() override { popLabel(); }
    void addButton(const char*, FAUSTFLOAT*) override {}
    void addCheckButton(const char*, FAUSTFLOAT*) override {}
    void addVerticalSlider(const char* l, FAUSTFLOAT* z, FAUSTFLOAT i, FAUSTFLOAT lo, FAUSTFLOAT hi, FAUSTFLOAT st) override { add(l, z, i, lo, hi, st); }
    void addHorizontalSlider(const char* l, FAUSTFLOAT* z, FAUSTFLOAT i, FAUSTFLOAT lo, FAUSTFLOAT hi, FAUSTFLOAT st) override { add(l, z, i, lo, hi, st); }
    void addNumEntry(const char* l, FAUSTFLOAT* z, FAUSTFLOAT i, FAUSTFLOAT lo, FAUSTFLOAT hi, FAUSTFLOAT st) override { add(l, z, i, lo, hi, st); }
    void addHorizontalBargraph(const char*, FAUSTFLOAT*, FAUSTFLOAT, FAUSTFLOAT) override {}
    void addVerticalBargraph(const char*, FAUSTFLOAT*, FAUSTFLOAT, FAUSTFLOAT) override {}
    void addSoundfile(const char*, const char*, Soundfile**) override {}
};

struct Engine {
    std::string name;
    long block = 0;          // blocks computed since init(): the time of the parameter trajectory
    std::vector<float> sent;  // the value of each control sent since init() (NaN: none)
    virtual ~Engine() {}
    virtual void init() = 0;
    virtual void compute(InputPorts& in, OutputPorts& out) = 0;
    // with BENCH_MOTION: resolves the controls (false when the engine cannot set them), sets control i
    // (returns whether commit() must follow), and applies the controls set before a block
    virtual bool bind() { return controls.empty(); }
    virtual bool set(int, float) { return false; }
    virtual void commit() {}
    void restart() {
        init();
        block = 0;
        sent.assign(controls.size(), NAN);
    }
    void move(long b) {
        bool pending = false;
        for (size_t i = 0; i < controls.size(); i++) {
            float v = controls[i].value(b);
            if (v != sent[i]) {
                sent[i] = v;
                pending |= set((int)i, v);
            }
        }
        if (pending) commit();
    }
};

struct AlignedDelete {
    std::align_val_t alignment;
    void operator()(void* storage) const noexcept { ::operator delete(storage, alignment); }
};

using AlignedStorage = std::unique_ptr<void, AlignedDelete>;

static AlignedStorage allocate_storage(size_t bytes, size_t minimum_alignment) {
    const std::align_val_t alignment{std::max<size_t>(16, minimum_alignment)};
    return AlignedStorage(bytes ? ::operator new(bytes, alignment) : nullptr, AlignedDelete{alignment});
}

struct OndaEngine : Engine {
    onda_processor_init_fn init_processor;
    onda_processor_process_fn process_block;
    AlignedStorage state;
    AlignedStorage params;
    std::vector<unsigned char> defaults;
    std::vector<long> offsets;  // of the controls in the parameter block
    OndaEngine(const char* n, onda_processor_init_fn i, onda_processor_process_fn p,
               size_t state_bytes, size_t state_alignment, size_t param_alignment,
               const unsigned char* defaults, size_t param_bytes)
        : init_processor(i), process_block(p), state(allocate_storage(state_bytes, state_alignment)),
          params(allocate_storage(param_bytes, param_alignment)) {
        name = n;
        this->defaults.assign(defaults, defaults + param_bytes);
    }
    void init() override {
        if (params) memcpy(params.get(), defaults.data(), defaults.size());
        uint32_t status = init_processor(params.get(), state.get(), ONDA_PROCESSOR_INIT_FULL,
                                         nullptr, nullptr, nullptr, nullptr, nullptr);
        if (status != ONDA_PROCESSOR_EXECUTION_OK) {
            fprintf(stderr, "%s: init failed %u\n", name.c_str(), status);
            exit(1);
        }
    }
    void compute(InputPorts& in, OutputPorts& out) override;
    bool bind() override;  // after onda_param_offsets (onda_meta.h, or engines.inc on Linux)
    bool set(int i, float v) override {
        memcpy(static_cast<unsigned char*>(params.get()) + offsets[(size_t)i], &v, sizeof v);
        return false;
    }
};

// Placement of the C++ classes generated by Faust (build.sh: new (bench_place(sizeof(C))) C()). The time of an
// object can depend on its address modulo 16 KB (frenchbell's ocpp: 11.6 ns, or 18 to 30 ns in a window of
// 960 bytes), and malloc gives a different address in each process. Each object gets its own block aligned on
// 16 KB, at the offset BENCH_PLACE (bytes, a multiple of 16; default 0), the same in every run.
// BENCH_PLACE=malloc gives the address back to malloc.
static std::vector<std::pair<void*, void*>> placed;  // object, its block
void* bench_place(size_t size) {
    static const long off = [] {
        const char* e = std::getenv("BENCH_PLACE");
        if (!e || !*e) return 0L;
        if (strcmp(e, "malloc") == 0) return -1L;
        char* end;
        long v = strtol(e, &end, 10);
        if (*end || v < 0 || v >= 16384 || v % 16) {
            fprintf(stderr, "BENCH_PLACE=%s: expected malloc or a multiple of 16 below 16384\n", e);
            exit(1);
        }
        return v;
    }();
    if (off < 0) return ::operator new(size);
    char* b = static_cast<char*>(aligned_alloc(16384, (off + size + 16383) / 16384 * 16384));
    if (!b) { fprintf(stderr, "bench_place: out of memory\n"); exit(1); }
    placed.emplace_back(b + off, b);
    return b + off;
}
static void release(dsp* p) {  // generated classes derive from dsp alone: the object starts at p
    auto it = std::find_if(placed.begin(), placed.end(), [p](auto& e) { return e.first == static_cast<void*>(p); });
    if (it == placed.end()) { delete p; return; }
    void* b = it->second;
    placed.erase(it);
    p->~dsp();
    free(b);
}

// A Faust dsp, or another engine behind the dsp interface (ext_dsp.h), which sets its controls itself.
struct FaustEngine : Engine {
    std::unique_ptr<dsp, void (*)(dsp*)> d;
    ext_dsp* ext;
    ControlsUI ui;
    std::vector<FAUSTFLOAT*> zones;
    // the engines of ext_dsp.h are told by their name (libfaust's LLVM dsp has no RTTI: no dynamic_cast)
    static bool is_ext(const std::string& n) {
        for (const char* p : {"cmaj-", "cxx", "flow", "ydsp"})
            if (n.compare(0, strlen(p), p) == 0) return true;
        return false;
    }
    FaustEngine(const char* n, dsp* p) : d(p, release), ext(is_ext(n) ? static_cast<ext_dsp*>(p) : nullptr) {
        name = n;
        if (!ext) d->buildUserInterface(&ui);
    }
    void init() override { d->init(SR); }
    void compute(InputPorts& in, OutputPorts& out) override { d->compute(BS, in.audio, out.audio); }
    bool bind() override {
        if (ext) {
            std::vector<std::string> keys;
            for (auto& c : controls) keys.push_back(c.key);
            return ext->bindParams(keys);
        }
        zones.clear();
        for (auto& c : controls) {
            auto it = ui.sliders.find(c.faust);
            if (it == ui.sliders.end()) { fprintf(stderr, "%s: no control %s\n", name.c_str(), c.faust.c_str()); return false; }
            zones.push_back(it->second.zone);
        }
        return true;
    }
    bool set(int i, float v) override {
        if (ext) return ext->setParam(i, v);
        *zones[(size_t)i] = FAUSTFLOAT(v);
        return false;
    }
    void commit() override {
        if (ext) ext->commitParams();
    }
};

#ifdef BENCH_GENERATED_ENGINES
#include "engines.inc"
#endif

bool OndaEngine::bind() {
    if ((size_t)onda_nparams != controls.size()) return false;
    offsets.assign(onda_param_offsets, onda_param_offsets + onda_nparams);
    for (size_t i = 0; i < offsets.size(); i++)
        if (offsets[i] < 0) { fprintf(stderr, "%s: no f32 parameter %s\n", name.c_str(), controls[i].onda.c_str()); return false; }
    return true;
}

void OndaEngine::compute(InputPorts& in, OutputPorts& out) {
    uint32_t status = process_block(state.get(), params.get(), input_count ? in.onda : nullptr,
                                    out.onda, 0, BS, ONDA_PROCESSOR_FULL_BLOCK,
                                    nullptr, nullptr, nullptr, nullptr, nullptr);
    if (status != ONDA_PROCESSOR_EXECUTION_OK) {
        fprintf(stderr, "%s: process failed %u\n", name.c_str(), status);
        exit(1);
    }
}

static double now_ns() {
    return (double)std::chrono::duration_cast<std::chrono::nanoseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

int main(int argc, char** argv) {
#ifdef __APPLE__
    pthread_set_qos_class_self_np(QOS_CLASS_USER_INTERACTIVE, 0);
#endif
#if defined(__linux__) && defined(__x86_64__)
    constexpr unsigned ftz_daz = (1u << 15) | (1u << 6);
    const char* flush = std::getenv("BENCH_FLUSH_DENORMALS");
    _mm_setcsr((_mm_getcsr() & ~ftz_daz) | (flush && *flush == '1' ? ftz_daz : 0));
#endif
    if (const char* m = std::getenv("BENCH_MOTION"); m && *m) {
        if (!strcmp(m, "static")) motion = Motion::fixed;
        else if (!strcmp(m, "steps")) motion = Motion::steps;
        else if (!strcmp(m, "moving")) motion = Motion::moving;
        else { fprintf(stderr, "BENCH_MOTION: static, steps or moving\n"); return 1; }
    }
    if (argc < 3 || argc > 6) {
        fprintf(stderr, "usage: %s file.dsp name [rounds] [round-ms] [ir-dir]\n", argv[0]);
        return 1;
    }
    const char* dspfile = argv[1];
    const char* tag = argv[2];
    int rounds = argc > 3 ? atoi(argv[3]) : 21;
    int round_ms = argc > 4 ? atoi(argv[4]) : 40;
    if (rounds < 1 || round_ms < 1) { fprintf(stderr, "rounds and round-ms must be positive\n"); return 1; }
    if (input_count > NCH || output_count < 1 || output_count > NCH) {
        fprintf(stderr, "%s: unsupported audio port count\n", tag);
        return 1;
    }

    // The factories outlive every DSP instance created from them.
    using FaustFactory = std::unique_ptr<llvm_dsp_factory, decltype(&deleteDSPFactory)>;
    std::vector<FaustFactory> factories;
    std::vector<std::unique_ptr<Engine>> engines;
    // A compiler that rejected the program yields no dsp.
    auto add_faust = [&](const char* n, dsp* p) {
        if (!p) return;
        if (p->getNumInputs() != input_count || p->getNumOutputs() != output_count) {
            fprintf(stderr, "%s: %s has incompatible audio ports\n", tag, n);
            release(p);
            return;
        }
        engines.emplace_back(new FaustEngine(n, p));
    };
#ifdef BENCH_GENERATED_ENGINES
    add_engines(engines, add_faust);
#else
    unsigned char defaults[std::max(1, ONDA_PARAM_SIZE)] = {};
    onda_write_defaults(defaults);
    engines.emplace_back(new OndaEngine("onda", onda_init_strict, onda_process_strict,
        ONDA_STATE_SIZE, ONDA_STATE_ALIGN, ONDA_PARAM_ALIGN, defaults, ONDA_PARAM_SIZE));
    engines.emplace_back(new OndaEngine("onda-fm", onda_init_fast, onda_process_fast,
        ONDA_STATE_SIZE, ONDA_STATE_ALIGN, ONDA_PARAM_ALIGN, defaults, ONDA_PARAM_SIZE));
    add_faust("cpp-scal", make_faust_scal_strict());
    add_faust("cpp-scal-fm", make_faust_scal_fast());
    add_faust("cpp-vec", make_faust_vec_strict());
    add_faust("cpp-vec-fm", make_faust_vec_fast());
    add_faust("cpp-vec-acc", make_faust_vecacc_fast());
    // faust -lang ocpp, and the option set elected by fcautotool
    add_faust("ocpp", make_faust_ocpp_strict());
    add_faust("ocpp-fm", make_faust_ocpp_fast());
    add_faust("best-fm", make_faust_best_fast());
    // the same two with SR fixed at 48 kHz at compile time (sr48/platform.lib), as onda does
    add_faust("ocpp48", make_faust_ocpp48_strict());
    add_faust("best48-fm", make_faust_best48_fast());
    if (motion != Motion::none) {
        add_faust("ocpp-nost", make_faust_ocpp_nost_strict());
        add_faust("ocpp-nost-fm", make_faust_ocpp_nost_fast());
    }
    // Cmajor: C++ from `cmaj generate` (clang strict and -ffast-math), and its own LLVM JIT at -O3 and -O4 (fast math)
    add_faust("cmaj-cpp", make_cmaj_cpp_strict());
    add_faust("cmaj-cpp-fm", make_cmaj_cpp_fast());
    add_faust("cmaj-jit", make_cmaj_jit(3));
    add_faust("cmaj-jit-fm", make_cmaj_jit(4));
    // hand-written C++ (dsp/NAME.cpp), clang strict and -ffast-math
    add_faust("cxx", make_cxx_strict());
    add_faust("cxx-fm", make_cxx_fast());
    // Flow (dsp/NAME.flow), flowc to C in library mode, clang strict and -ffast-math
    add_faust("flow", make_flow_strict());
    add_faust("flow-fm", make_flow_fast());
    // the same port through flowc's MLIR backend, strict only
    add_faust("flow-mlir", make_flow_mlir());
#endif
    // YUP's YDSP JIT (asmjit), strict and with its default fastMath
    add_faust("ydsp", make_ydsp(0));
    add_faust("ydsp-fm", make_ydsp(1));
    const char* llvm_variants[][6] = {{"llvm-scal", "-I", FAUSTLIB, "-scal", nullptr, nullptr},
                                      {"llvm-vec", "-I", FAUSTLIB, "-vec", "-vs", "32"},
                                      // SR fixed at 48 kHz: sr48/ holds the libraries with platform.lib's SR = 48000.0
                                      {"llvm48", "-I", SR48DIR, "-scal", nullptr, nullptr},
#ifdef BENCH_GENERATED_ENGINES
                                      {"llvm48-vec", "-I", SR48DIR, "-vec", "-vs", "32"},
#endif
    };
    const char* faust_opt = std::getenv("FAUST_OPT");
    bool llvm_no_fast = faust_opt && strcmp(faust_opt, "FAUST_LLVM_NO_FM") == 0;
    for (auto& v : llvm_variants) {
        std::string err;
        int n = v[4] ? 5 : 3;
        FaustFactory factory(createDSPFactoryFromFile(dspfile, n, &v[1], "", err, -1), deleteDSPFactory);
        if (!factory) { fprintf(stderr, "%s: %s: %s\n", tag, v[0], err.c_str()); continue; }
        std::string label = std::string(v[0]) + (llvm_no_fast ? "-no-fm" : "");
        if (argc > 5 && *argv[5] && !writeDSPFactoryToIRFile(factory.get(), std::string(argv[5]) + "/" + label + ".ll")) {
            fprintf(stderr, "%s: %s IR export failed\n", tag, label.c_str());
            return 1;
        }
        auto* registered = factory.get();
        factories.push_back(std::move(factory));
        add_faust(label.c_str(), registered->createDSPInstance());
    }

    // BENCH_ENGINES="cpp-,ocpp,flow-mlir" keeps only the engines whose name starts with one of these prefixes
    // (the reference cpp-scal, and ocpp-nost for the motion pass, must be among them)
    if (const char* only = std::getenv("BENCH_ENGINES"); only && *only) {
        std::vector<std::string> prefixes;
        std::stringstream list(only);
        for (std::string p; std::getline(list, p, ',');) if (!p.empty()) prefixes.push_back(p);
        engines.erase(std::remove_if(engines.begin(), engines.end(), [&](const auto& e) {
            return std::none_of(prefixes.begin(), prefixes.end(), [&](const std::string& p) { return e->name.compare(0, p.size(), p) == 0; });
        }), engines.end());
    }

    // The controls of the motion pass: dsp/NAME.params, their default value and range read from the sliders of
    // cpp-scal (without the file, every slider); an engine that cannot set them all is left out.
    if (motion != Motion::none) {
        auto it = std::find_if(engines.begin(), engines.end(), [](const auto& e) { return e->name == "cpp-scal"; });
        if (it == engines.end()) { fprintf(stderr, "%s: missing cpp-scal reference\n", tag); return 1; }
        const auto& sliders = static_cast<FaustEngine&>(**it).ui.sliders;
        std::string pf(dspfile);
        pf = pf.substr(0, pf.rfind('.')) + ".params";
        std::ifstream f(pf);
        for (std::string line; std::getline(f, line);) {
            if (line.empty() || line[0] == '#') continue;
            std::vector<std::string> col;
            for (size_t a = 0, b; ; a = b + 1) {
                b = line.find('\t', a);
                col.push_back(line.substr(a, b == std::string::npos ? b : b - a));
                if (b == std::string::npos) break;
            }
            auto sl = sliders.find(col.size() > 1 ? col[1] : "");
            if (col.size() != 6 || sl == sliders.end()) { fprintf(stderr, "%s: %s: bad line: %s\n", tag, pf.c_str(), line.c_str()); return 1; }
            controls.push_back({col[0], col[1], col[2], sl->second.init, sl->second.lo, sl->second.hi, sl->second.step});
        }
        if (!f.is_open()) {  // no .params (a set of pinned ports, SOURCES=...): every slider, which only Faust can set
            for (auto& [address, sl] : sliders) controls.push_back({address, address, "", sl.init, sl.lo, sl.hi, sl.step});
        } else if (controls.size() != sliders.size())
            fprintf(stderr, "%s: %zu sliders, %zu controls in %s\n", tag, sliders.size(), controls.size(), pf.c_str());
        for (auto e = engines.begin(); e != engines.end();) {
            if ((*e)->bind()) { ++e; continue; }
            fprintf(stderr, "%s: %s cannot set the controls of %s, left out\n", tag, (*e)->name.c_str(), pf.c_str());
            e = engines.erase(e);
        }
    }

    // Input: 64 blocks of deterministic white noise, cycled.
    const int NB = 64;
    std::vector<float> noise((size_t)NB * BS * NCH);
    uint32_t seed = 22222;
    for (auto& x : noise) { seed = seed * 1664525u + 1013904223u; x = ((int32_t)seed) * (0.5f / 2147483648.0f); }
    alignas(64) float obuf[NCH][BS] = {};  // each channel starts on a cache line
    InputPorts inputs[NB];
    OutputPorts out;
    for (int c = 0; c < NCH; c++) {
        out.onda[c] = out.audio[c] = obuf[c];
    }
    for (int b = 0; b < NB; b++) {
        for (int c = 0; c < NCH; c++) {
            inputs[b].onda[c] = inputs[b].audio[c] = &noise[((size_t)b * NCH + c) * BS];
        }
    }

    // the controls are moved before each block only in the steps and moving scenarios
    const bool moving = motion == Motion::steps || motion == Motion::moving;
    auto run_blocks = [&](Engine& e, int nblocks, int start) {
        for (int b = 0; b < nblocks; b++) {
            if (moving) e.move(e.block);
            e.compute(inputs[(start + b) % NB], out);
            e.block++;
        }
    };

    // 1. Output equivalence: 4 s rendered from a fresh instance, against cpp-scal (strict). With BENCH_MOTION,
    //    also against ocpp-nost (strict): the settled regime and the call memo must not change the output.
    const int NCMP = 4 * SR / BS;
    auto render = [&](Engine& e) {
        std::vector<float> o;
        o.reserve((size_t)NCMP * BS * NCH);
        e.restart();
        for (int b = 0; b < NCMP; b++) {
            run_blocks(e, 1, b);
            for (const auto& channel : obuf) o.insert(o.end(), channel, channel + BS);
        }
        return o;
    };
    auto find_engine = [&](const char* n) {
        auto it = std::find_if(engines.begin(), engines.end(), [&](const auto& e) { return e->name == n; });
        return it == engines.end() ? nullptr : it->get();
    };
    Engine* reference = find_engine("cpp-scal");
    if (!reference) { fprintf(stderr, "%s: missing cpp-scal reference\n", tag); return 1; }
    std::vector<float> ref = render(*reference);
    double energy = 0;
    for (float sample : ref) energy += double(sample) * sample;
    double refrms = sqrt(energy / ref.size());
    Engine* witness = motion != Motion::none ? find_engine("ocpp-nost") : nullptr;
    std::vector<float> wit;
    if (witness) wit = render(*witness);

    struct Error { double max_abs = 0, rel_rms = 0; bool finite = true; };
    auto compare = [&](const std::vector<float>& o, const std::vector<float>& r) {
        Error err;
        double squared = 0, renergy = 0;
        for (size_t j = 0; j < o.size(); j++) {
            double d = fabs(double(o[j]) - r[j]);
            if (!std::isfinite(o[j])) err.finite = false;
            err.max_abs = std::max(err.max_abs, d);
            squared += d * d;
            renergy += double(r[j]) * r[j];
        }
        err.rel_rms = renergy > 0 ? sqrt(squared / renergy) : 0;
        return err;
    };
    std::vector<Error> errors(engines.size()), witness_errors(engines.size());
    for (size_t i = 0; i < engines.size(); i++) {
        std::vector<float> o = render(*engines[i]);
        errors[i] = compare(o, ref);
        if (witness) witness_errors[i] = compare(o, wit);
    }

    // 2. Timing: warm-up, then rounds interleaved across engines (shuffled order each round).
    for (auto& e : engines) { e->restart(); run_blocks(*e, 2000, 0); }
    // Calibrate blocks per round against the slowest engine.
    double worst = 0;
    for (auto& e : engines) {
        double t0 = now_ns(); run_blocks(*e, 200, 0); double t = (now_ns() - t0) / 200;
        worst = std::max(worst, t);
    }
    int K = std::max(50, (int)(round_ms * 1e6 / worst));
    std::vector<std::vector<double>> times(engines.size());
    std::vector<size_t> order(engines.size());
    for (size_t i = 0; i < order.size(); i++) order[i] = i;
    uint32_t rs = 12345;
    for (int r = 0; r < rounds; r++) {
        for (size_t i = order.size() - 1; i > 0; i--) { rs = rs * 1664525u + 1013904223u; std::swap(order[i], order[rs % (i + 1)]); }
        for (size_t idx : order) {
            Engine& e = *engines[idx];
            double t0 = now_ns();
            run_blocks(e, K, r * 7);
            times[idx].push_back((now_ns() - t0) / ((double)K * BS));
        }
    }
    // 3. Per-block trace (BENCH_TRACE=FILE, steps scenario only): the time of each block of the period of
    //    2 STEP_T blocks (a step out at offset STEP_T, back at 0), median over 16 periods after one period of
    //    warm-up, engine after engine. Lines: tag engine offset ns_per_sample (the clock read is included).
    if (const char* tf = std::getenv("BENCH_TRACE"); tf && *tf && motion == Motion::steps) {
        FILE* f = fopen(tf, "w");
        if (!f) { fprintf(stderr, "%s: cannot write %s\n", tag, tf); return 1; }
        const int P = 2 * STEP_T, NP = 16;
        for (auto& e : engines) {
            e->restart();
            run_blocks(*e, P, 0);
            std::vector<std::vector<double>> bt(P);
            for (int k = 0; k < NP; k++)
                for (int o = 0; o < P; o++) {
                    double t0 = now_ns();
                    run_blocks(*e, 1, o);
                    bt[o].push_back(now_ns() - t0);
                }
            for (int o = 0; o < P; o++) {
                std::sort(bt[o].begin(), bt[o].end());
                fprintf(f, "%s\t%s\t%d\t%.4f\n", tag, e->name.c_str(), o, bt[o][NP / 2] / BS);
            }
        }
        fclose(f);
    }
    // Print: tag engine median_ns_per_sample min mad maxabsdiff relrms finite refrms
    for (size_t i = 0; i < engines.size(); i++) {
        auto t = times[i];
        std::sort(t.begin(), t.end());
        double med = t[t.size() / 2];
        std::vector<double> dev;
        for (double x : t) dev.push_back(fabs(x - med));
        std::sort(dev.begin(), dev.end());
        const auto& err = errors[i];
        printf("%s\t%s\t%.4f\t%.4f\t%.4f\t%.3g\t%.3g\t%s\t%.4g", tag, engines[i]->name.c_str(), med, t[0],
               dev[dev.size() / 2], err.max_abs, err.rel_rms, err.finite ? "finite" : "NONFINITE", refrms);
        // with BENCH_MOTION, three more columns: maxabsdiff and relrms against ocpp-nost ("-" without it), and the
        // number of controls the trajectory moves
        if (motion != Motion::none) {
            if (witness) printf("\t%.3g\t%.3g", witness_errors[i].max_abs, witness_errors[i].rel_rms);
            else printf("\t-\t-");
            printf("\t%zu", controls.size());
        }
        printf("\n");
    }
    return 0;
}
