% Constants
G = 6.674 * 10^(-11); % Gravitational constant, m^3 kg^-1 s^-2
M = 5.972 * 10^24;    % Mass of Earth, kg
R_earth = 6371 * 10^3; % Radius of Earth, m
h = 600 * 10^3;       % Height of satellite, m

% Orbital radius
R = R_earth + h;

% Orbital speed
v = sqrt(G * M / R);

% Display the result
fprintf('The orbital speed of a satellite at 600 km altitude is %.2f km/s\n', v / 1000);
