#!/bin/bash
# faust of the ocpp* and best* engines with SR fixed at 48 kHz at compile time: SR48DIR (sr48/ by
# default) is a copy of the faustlibraries .lib files where platform.lib says SR = 48000.0
# (faust resolves platform.lib next to maths.lib first, so the whole set is copied).
H="$(cd "$(dirname "$0")/.." && pwd)"
exec "${FAUST_CERT_BIN:-$H/tools/${CERT_BIN:-faust-cert7}}" "$@" -I "${SR48DIR:-$H/sr48}"
