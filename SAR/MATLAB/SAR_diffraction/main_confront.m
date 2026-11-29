clear;
close all;
clc;

load ArleighBurkeClassDestroyer_diffraction_projection_points.txt

xy = ArleighBurkeClassDestroyer_diffraction_projection_points;

% 使用 scatter 函数的颜色参数
scatter(xy(:, 2), xy(:, 1), [], xy(:, 3), 'filled');
axis equal;
grid on;
colorbar; % 添加颜色条以显示颜色映射