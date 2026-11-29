%--------------------------------------------------------------------------
% Pure Proportional Navigation Guidance Law 
%
% * This script contains an over-simplified kinematics simulation that
%   demonstrates the use of pure pro-nav for target pursuit. 
%
% * All positions, velocities, and angels are in the inertial frame (NED).
%
% * Kinematics assume all commands are executed perfectly and immediately.
% 
% Resources:
% * Zarchan, P., 2007. Tactical and Stratigic Missile Guidance, 
%   AIAA Press, 
% 
% * Stevens, B.L., Lewis, F.L. and Johnson, E.N., 2015. Aircraft control 
%   and simulation: dynamics, controls design, and autonomous systems.
%   John Wiley & Sons.
% 
% * Ben Dickinson's toturial series: 
%   - Kinematics for Simulation of Proportional Navigation Rev 2
%     Section 3 Module 2 - Missile Guidance
%   - How to Code Proportional Navigation in Matlab or Octave
%     Missile Guidance Fundamentals - Appendix A
%
% Ben Raanan, Monterey Bay Aquarium Research Institute (MBARI), Feb 12 2022
%--------------------------------------------------------------------------
clear; close all

%
%
% IMPORTANT REFERENCE:
% https://en.wikipedia.org/wiki/Proportional_navigation
%

% Pro-Nav gain, unitless (typically set between 3-5)
N = 5;

% Pursuer init prams
pursuer.N   =  0; % north pos, m
pursuer.E   =  0; % east pos, m
pursuer.H   =  0; % height pos, m

% pursuer.psi =  0; % heading, rad
% pursuer.tht =  60 / 180.0 * pi;% pitch, rad

pursuer.Nv  =  0; %pursuer.V * cos(pursuer.tht) * cos(pursuer.psi); % north velocity, m/s
pursuer.Ev  =  0; %pursuer.V * cos(pursuer.tht) * sin(pursuer.psi); % east velocity, m/s
pursuer.Hv  =  -600; %pursuer.V * sin(pursuer.tht);
pursuer.V   =  sqrt(pursuer.Nv^2 + pursuer.Ev^2 + pursuer.Hv^2); % velocity magnitude, m/s

% Target init prams
target.anchored = false; % fix target to init pos when true
target.N   =  25000; % north pos, m
target.E   =  30000;   % east pos, m
target.H   =  -6000;
target.Nv  =  200; % north velocity, m/s
target.Ev  =  100; % east velocity, m/s
target.Hv  =  0;  % H velocity, m/s
target.V   = sqrt(target.Nv^2 + target.Ev^2 + target.Hv^2); % velocity magnitude, m/s

% Current prams
% Applied as a disturbance to pursuer's and target's velocity
current.Nv =  0.0; % north velocity, m/s
current.Ev =  0.0; % east velocity, m/s

% Sim params
S  = 1000;    % max sim duration, seconds
dt = 0.4;     % time-step size, seconds
Niter = S/dt; % max iteration num

g = 9.8; % m/s^2
overload = 30 * g;

% Pre-allocate logger
logger.t   = nan(1, Niter);    % elapsed time
logger.pN  = nan(1, Niter);    % pursuer north pos
logger.pE  = nan(1, Niter);    % pursuer east pos
logger.pH  = nan(1, Niter);    % pursuer height pos
logger.pNv = nan(1, Niter);    % pursuer north vel
logger.pEv = nan(1, Niter);    % pursuer east vel
% logger.psi = nan(1, Niter);    % pursuer heading angle

logger.tN  = nan(1, Niter);    % target north pos
logger.tE  = nan(1, Niter);    % target east pos
logger.tH  = nan(1, Niter);    % target height pos
logger.tNv = nan(1, Niter);    % target north vel
logger.tEv = nan(1, Niter);    % target east vel

logger.Omega = nan(1, Niter);    % pursuer omega
logger.Acceleration = nan(1, Niter);    % pursuer acceleration

logger.Range   = nan(1, Niter);    % pursuer/target range

%--------------------------------------------------------------------------
% Init sim
%--------------------------------------------------------------------------
% relative position
R_last = [(target.N - pursuer.N);...         % delta N
           (target.E - pursuer.E);            % delta E
           (target.H - pursuer.H)];	       % delta H

% Target pos
target.N = target.N + target.Nv*dt;
target.E = target.E + target.Ev*dt;
target.H = target.H + target.Hv*dt;

% Pursuer pos
pursuer.N = pursuer.N + pursuer.Nv*dt;
pursuer.E = pursuer.E + pursuer.Ev*dt;
pursuer.H = pursuer.H + pursuer.Hv*dt;

%--------------------------------------------------------------------------
% Run sim
%--------------------------------------------------------------------------
for k = 1:Niter
    
    % Relative position in the inertial frame, m
    R = [(target.N - pursuer.N);... % delta N
         (target.E - pursuer.E);    % delta E
         (target.H - pursuer.H)];   % delta H


    if k > 200
        target.Hv = -100;
    end

    Vp = [pursuer.Nv; pursuer.Ev; pursuer.Hv];

    Vr = [(target.Nv - pursuer.Nv);... % delta Nv
          (target.Ev - pursuer.Ev);    % delta Ev
          (target.Hv - pursuer.Hv)];   % delta Hv

    Omega = cross(R, Vr) ./ dot(R, R);

    if (norm(Omega) < 1E-20)
        break;
    end
    
    % acceleration normal to line of sight:
%   a = -N .* norm(Vr) ./ norm(R) .* (cross(R, Omega));

    % acceleration normal to missile vector
    a = -N .* norm(Vr) ./ norm(Vp) .* (cross(Vp, Omega));

    if (norm(a) > overload)
        break;
    end

    VpNew = Vp + a .* dt;
    pursuer.Nv = VpNew(1);
    pursuer.Ev = VpNew(2);
    pursuer.Hv = VpNew(3);

    pursuer.N = pursuer.N + pursuer.Nv .* dt;
    pursuer.E = pursuer.E + pursuer.Ev .* dt;
    pursuer.H = pursuer.H + pursuer.Hv .* dt;

    target.N = target.N + target.Nv .* dt;
    target.E = target.E + target.Ev .* dt;
    target.H = target.H + target.Hv .* dt;
    
    %-------------------------------------
    % Log time-step data
    logger.t(k)   = k*dt;
    logger.pN(k)  = pursuer.N;
    logger.pE(k)  = pursuer.E;
    logger.pH(k)  = pursuer.H;
    logger.pNv(k) = pursuer.Nv;
    logger.pEv(k) = pursuer.Ev;
%     logger.psi(k) = pursuer.psi;
    logger.tN(k)  = target.N;
    logger.tE(k)  = target.E;
    logger.tH(k)  = target.H;
    logger.tNv(k) = target.Nv;
    logger.tEv(k) = target.Ev;
    logger.Range(k)   = norm(R);

    logger.Omega(k)   = norm(Omega);
    logger.Acceleration(k)   = norm(a);

    if norm(R) < 50
        break;
    end
    
end

%--------------------------------------------------------------------------
% Visualize results
%--------------------------------------------------------------------------
close all;

% Impact index
[M,I] = min(logger.Range);

% Range
%-------------------------------------
figure;
plot(logger.t,logger.Range); hold on;
scatter(I*dt, M, 'filled')
title(['Pure Proportional Navigation, N = ' num2str(N) ])
legend('Range',...
    ['Intercept: r = ' num2str(M) ' m, t = ' num2str(I*dt) ' s'],...
    'Location','nw')
ylabel('Range (m)')
xlabel('Elapsed time (sec)')
set(gca, 'YDir', 'reverse')

% Heading
%-------------------------------------
rad2deg = @(x) x*180/pi;  % helper function

% figure;
% plot(logger.t, rad2deg(logger.psi)); hold on;
% plot(logger.t, rad2deg(logger.Lambda)); hold on;
% title(['Pure Proportional Navigation, N = ' num2str(N) ])
% legend('Pursuer heading', 'Bearing to target', 'Location', 'nw' )
% ylabel('Heading angle (deg)')
% xlabel('Elapsed time (sec)')

% Position
%-------------------------------------
figure;
scatter3(logger.pE, logger.pN, -logger.pH, 'filled'); hold on;
scatter3(logger.tE, logger.tN, -logger.tH,'filled');
set(gca, 'DataAspectRatio',[1 1 1]);
title(['Pure Proportional Navigation, N = ' num2str(N) ])
legend('Pursuer', 'Target', 'Location', 'southoutside',...
    'Orientation','horizontal')
xlabel('+E (m)')
ylabel('+N (m)')
ylabel('+H (m)')
