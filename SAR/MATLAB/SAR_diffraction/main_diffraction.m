clear all;
close all;
clc;

load ArleighBurkeClassDestroyer_confront_T.txt
load ArleighBurkeClassDestroyer_confront_x.txt
load ArleighBurkeClassDestroyer_confront_y.txt
load ArleighBurkeClassDestroyer_confront_z.txt

T = ArleighBurkeClassDestroyer_confront_T + 1;
x = ArleighBurkeClassDestroyer_confront_x;
y = ArleighBurkeClassDestroyer_confront_y;
z = ArleighBurkeClassDestroyer_confront_z;


% 绘制三角网格图
trimesh(T, x, y, z);

% 添加颜色数据（如果需要）
C = z; % 假设我们使用高度数据作为颜色数据
h = trimesh(T, x, y, z, C, 'EdgeColor', 'black'); % 隐藏边缘线

% 添加颜色条
colormap(jet); % 设置颜色映射
colorbar;

% 调整视角
view(3);
axis tight; % 调整坐标轴范围与网格紧密匹配
axis equal;
xlabel('x');
ylabel('y');
zlabel('z');