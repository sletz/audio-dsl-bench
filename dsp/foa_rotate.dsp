import("stdfaust.lib");
// foa_rotate: a first-order ambisonic encoder, a rotation of the sound field about its three axes, the
// vertical one turning at a steady speed, and a decoder to four speakers at the corners of a tetrahedron
// (Gerzon 1973).
azimuth = hslider("azimuth", 30.0, -180.0, 180.0, 0.04);
elevation = hslider("elevation", 20.0, -90.0, 90.0, 0.02);
spin = hslider("spin", 0.5, -5.0, 5.0, 0.001);
pitch = hslider("pitch", 15.0, -90.0, 90.0, 0.02);
roll = hslider("roll", 10.0, -90.0, 90.0, 0.02);
rad = ma.PI/180.0;
encode(x) = x*0.70710678, x*(cos(azimuth*rad)*cos(elevation*rad)), x*(sin(azimuth*rad)*cos(elevation*rad)), x*sin(elevation*rad);
ph = (+(spin/ma.SR) : \(x).(x - floor(x))) ~ _;
turn(c, s, a, b) = c*a - s*b, s*a + c*b;
rollx(w, x, y, z) = w, x, turn(cos(roll*rad), sin(roll*rad), y, z);
pitchy(w, x, y, z) = w, (turn(cos(pitch*rad), sin(pitch*rad), z, x) : ro.cross(2)), y : _, _, ro.cross(2);
yawz(w, x, y, z) = w, turn(cos(2.0*ma.PI*ph), sin(2.0*ma.PI*ph), x, y), z;
decode(w, x, y, z) = a + b*(x + y + z), a + b*(x - y - z), a + b*(y - x - z), a + b*(z - x - y)
  with { a = 0.35355339*w; b = 0.4330127; };
process = encode : rollx : pitchy : yawz : decode;
