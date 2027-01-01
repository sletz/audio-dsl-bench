import("stdfaust.lib");
// lorenz: the Lorenz system integrated by Euler steps, x and y as a stereo pair. speed is the system's time
// per second. The system is chaotic and two roundings drift apart, so the state is restarted every 4096
// samples. Lorenz 1963.
speed = hslider("speed", 50.0, 5.0, 100.0, 0.009);
sigma = hslider("sigma", 10.0, 5.0, 15.0, 0.001);
rho = hslider("rho", 28.0, 20.0, 40.0, 0.002);
beta = hslider("beta", 2.6666667, 1.0, 4.0, 0.0003);
dt = speed/ma.SR;
start = ((+(1) : &(4095)) ~ _) == 1;
lorenz = step ~ (_, _, _) with {
  step(x, y, z) = select2(start, x + dt*(sigma*(y - x)), 1.0),
                  select2(start, y + dt*(x*(rho - z) - y), 1.0),
                  select2(start, z + dt*(x*y - beta*z), rho - 1.0);
};
process = lorenz : (*(0.04), *(0.04), !);
