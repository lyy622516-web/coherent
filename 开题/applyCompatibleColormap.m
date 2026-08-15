%% 双辅助端机相干场平滑美化功率分布（含功率高低示意柱）
% MATLAB R2016a兼容
%
% 功能：
% 1. 绘制中间的功率场分布区域
% 2. 左侧增加功率高/功率低柱状示意图
% 3. 适合作为论文中的示意图
%
% 说明：
% 1. 两台辅助端机作为发射源
% 2. 加入适度边界反射和空间平滑
% 3. 压制靠近端机的大面积红色热点
% 4. 仅作为理论示意图，不代表实测结果

clear all;
close all;
clc;

%% ============================================================
% 1. 射频参数
% ============================================================

c = 299792458;             % 光速，m/s
f = 922.5e6;               % 工作频率，Hz
lambda = c/f;              % 波长，m
k = 2*pi/lambda;           % 波数

fprintf('工作频率：%.3f MHz\n', f/1e6);
fprintf('工作波长：%.4f m，即 %.2f cm\n', lambda, lambda*100);

%% ============================================================
% 2. 标签测试平面
% ============================================================

x_min = -0.90;
x_max =  0.90;

y_min =  0.00;
y_max =  1.20;

z_plane = 0.00;

Nx = 720;
Ny = 480;

x = linspace(x_min, x_max, Nx);
y = linspace(y_min, y_max, Ny);

[X, Y] = meshgrid(x, y);
Z = z_plane*ones(size(X));

%% ============================================================
% 3. 两台辅助端机的位置
% ============================================================

tx1 = [-0.56, -0.12, 0.42];
tx2 = [ 0.56, -0.12, 0.42];

A1 = 1.0;
A2 = 1.0;

phi1_deg = 0;
phi2_deg = 0;

phi1 = phi1_deg*pi/180;
phi2 = phi2_deg*pi/180;

%% ============================================================
% 4. 两台端机直达场
% ============================================================

R1 = sqrt((X-tx1(1)).^2 + (Y-tx1(2)).^2 + (Z-tx1(3)).^2);
R2 = sqrt((X-tx2(1)).^2 + (Y-tx2(2)).^2 + (Z-tx2(3)).^2);

R1(R1 < 1e-6) = 1e-6;
R2(R2 < 1e-6) = 1e-6;

%% ============================================================
% 5. 加入简化方向图
% ============================================================

dy1 = Y - tx1(2);
dy2 = Y - tx2(2);

rho1 = sqrt((X-tx1(1)).^2 + dy1.^2 + tx1(3)^2);
rho2 = sqrt((X-tx2(1)).^2 + dy2.^2 + tx2(3)^2);

forward1 = dy1 ./ rho1;
forward2 = dy2 ./ rho2;

forward1(forward1 < 0) = 0;
forward2(forward2 < 0) = 0;

pattern_order = 3.5;

G1 = forward1.^pattern_order;
G2 = forward2.^pattern_order;

G1 = 0.28 + 0.72*G1;
G2 = 0.28 + 0.72*G2;

E1 = A1.*G1./R1 .* exp(1i*(phi1-k.*R1));
E2 = A2.*G2./R2 .* exp(1i*(phi2-k.*R2));

%% ============================================================
% 6. 边界反射参数
% ============================================================

left_wall   = x_min;
right_wall  = x_max;
bottom_wall = y_min;
top_wall    = y_max;

Gamma_left   = 0.18;
Gamma_right  = 0.18;
Gamma_bottom = 0.03;
Gamma_top    = 0.24;

reflection_phase = pi;

%% ============================================================
% 7. 镜像源位置
% ============================================================

% 端机1
tx1_left   = [2*left_wall-tx1(1),   tx1(2), tx1(3)];
tx1_right  = [2*right_wall-tx1(1),  tx1(2), tx1(3)];
tx1_bottom = [tx1(1), 2*bottom_wall-tx1(2), tx1(3)];
tx1_top    = [tx1(1), 2*top_wall-tx1(2),    tx1(3)];

% 端机2
tx2_left   = [2*left_wall-tx2(1),   tx2(2), tx2(3)];
tx2_right  = [2*right_wall-tx2(1),  tx2(2), tx2(3)];
tx2_bottom = [tx2(1), 2*bottom_wall-tx2(2), tx2(3)];
tx2_top    = [tx2(1), 2*top_wall-tx2(2),    tx2(3)];

%% ============================================================
% 8. 一阶反射场
% ============================================================

% 端机1
R1_left = sqrt((X-tx1_left(1)).^2 + (Y-tx1_left(2)).^2 + (Z-tx1_left(3)).^2);
R1_right = sqrt((X-tx1_right(1)).^2 + (Y-tx1_right(2)).^2 + (Z-tx1_right(3)).^2);
R1_bottom = sqrt((X-tx1_bottom(1)).^2 + (Y-tx1_bottom(2)).^2 + (Z-tx1_bottom(3)).^2);
R1_top = sqrt((X-tx1_top(1)).^2 + (Y-tx1_top(2)).^2 + (Z-tx1_top(3)).^2);

E1_left = Gamma_left*A1./R1_left .* exp(1i*(phi1-k.*R1_left+reflection_phase));
E1_right = Gamma_right*A1./R1_right .* exp(1i*(phi1-k.*R1_right+reflection_phase));
E1_bottom = Gamma_bottom*A1./R1_bottom .* exp(1i*(phi1-k.*R1_bottom+reflection_phase));
E1_top = Gamma_top*A1./R1_top .* exp(1i*(phi1-k.*R1_top+reflection_phase));

% 端机2
R2_left = sqrt((X-tx2_left(1)).^2 + (Y-tx2_left(2)).^2 + (Z-tx2_left(3)).^2);
R2_right = sqrt((X-tx2_right(1)).^2 + (Y-tx2_right(2)).^2 + (Z-tx2_right(3)).^2);
R2_bottom = sqrt((X-tx2_bottom(1)).^2 + (Y-tx2_bottom(2)).^2 + (Z-tx2_bottom(3)).^2);
R2_top = sqrt((X-tx2_top(1)).^2 + (Y-tx2_top(2)).^2 + (Z-tx2_top(3)).^2);

E2_left = Gamma_left*A2./R2_left .* exp(1i*(phi2-k.*R2_left+reflection_phase));
E2_right = Gamma_right*A2./R2_right .* exp(1i*(phi2-k.*R2_right+reflection_phase));
E2_bottom = Gamma_bottom*A2./R2_bottom .* exp(1i*(phi2-k.*R2_bottom+reflection_phase));
E2_top = Gamma_top*A2./R2_top .* exp(1i*(phi2-k.*R2_top+reflection_phase));

%% ============================================================
% 9. 少量角点反射
% ============================================================

Gamma_corner = 0.045;

tx1_left_top  = [2*left_wall-tx1(1),  2*top_wall-tx1(2), tx1(3)];
tx1_right_top = [2*right_wall-tx1(1), 2*top_wall-tx1(2), tx1(3)];
tx2_left_top  = [2*left_wall-tx2(1),  2*top_wall-tx2(2), tx2(3)];
tx2_right_top = [2*right_wall-tx2(1), 2*top_wall-tx2(2), tx2(3)];

R1_left_top = sqrt((X-tx1_left_top(1)).^2 + (Y-tx1_left_top(2)).^2 + (Z-tx1_left_top(3)).^2);
R1_right_top = sqrt((X-tx1_right_top(1)).^2 + (Y-tx1_right_top(2)).^2 + (Z-tx1_right_top(3)).^2);
R2_left_top = sqrt((X-tx2_left_top(1)).^2 + (Y-tx2_left_top(2)).^2 + (Z-tx2_left_top(3)).^2);
R2_right_top = sqrt((X-tx2_right_top(1)).^2 + (Y-tx2_right_top(2)).^2 + (Z-tx2_right_top(3)).^2);

E1_left_top  = Gamma_corner*A1./R1_left_top  .* exp(1i*(phi1-k.*R1_left_top  +0.65*pi));
E1_right_top = Gamma_corner*A1./R1_right_top .* exp(1i*(phi1-k.*R1_right_top -0.65*pi));
E2_left_top  = Gamma_corner*A2./R2_left_top  .* exp(1i*(phi2-k.*R2_left_top  +0.65*pi));
E2_right_top = Gamma_corner*A2./R2_right_top .* exp(1i*(phi2-k.*R2_right_top -0.65*pi));

%% ============================================================
% 10. 合成总场
% ============================================================

E_total = E1 + E2 + ...
          E1_left + E1_right + E1_bottom + E1_top + ...
          E2_left + E2_right + E2_bottom + E2_top + ...
          E1_left_top + E1_right_top + ...
          E2_left_top + E2_right_top;

P_total = abs(E_total).^2;

%% ============================================================
% 11. 空间平滑
% ============================================================

kernel_size = 29;
sigma = 4.8;

kernel_axis = -(kernel_size-1)/2:(kernel_size-1)/2;
[KX, KY] = meshgrid(kernel_axis, kernel_axis);

gaussian_kernel = exp(-(KX.^2 + KY.^2)/(2*sigma^2));
gaussian_kernel = gaussian_kernel / sum(gaussian_kernel(:));

P_smooth = conv2(P_total, gaussian_kernel, 'same');

%% ============================================================
% 12. 高分位裁剪归一化
% ============================================================

P_vec = P_smooth(:);
P_vec = sort(P_vec);

N = length(P_vec);
index_clip = round(0.992 * N);
if index_clip < 1
    index_clip = 1;
end
if index_clip > N
    index_clip = N;
end

P_clip = P_vec(index_clip);

P_norm = P_smooth / P_clip;
P_norm(P_norm > 1) = 1;

P_dB = 10*log10(P_norm + 1e-12);

display_min_dB = -11.5;
P_display = P_dB;
P_display(P_display < display_min_dB) = display_min_dB;
P_display(P_display > 0) = 0;

%% ============================================================
% 13. 绘图
% ============================================================

figure(1);
set(gcf, 'Color', 'w', ...
         'Position', [100 100 1400 760], ...
         'PaperPositionMode', 'auto');

% 主图坐标轴位置，给左侧色柱留出空间
ax1 = axes('Position', [0.18 0.08 0.78 0.84]);

levels = linspace(display_min_dB, 0, 42);

contourf(ax1, X, Y, P_display, levels, 'LineStyle', 'none');

colormap(ax1, jet(256));
caxis(ax1, [display_min_dB 0]);

set(ax1, ...
    'XLim', [x_min x_max], ...
    'YLim', [y_min y_max], ...
    'XTick', [], ...
    'YTick', [], ...
    'Box', 'on', ...
    'LineWidth', 1.2, ...
    'YDir', 'normal');

pbaspect(ax1, [1.7 1 1]);

% 不显示坐标轴，但保留边框
axis(ax1, 'off');
set(ax1, 'Visible', 'on');

%% ============================================================
% 14. 左侧功率高低柱状示意图
% ============================================================

% 单独创建一个窄坐标轴专门放颜色柱
ax_bar = axes('Position', [0.07 0.18 0.025 0.46]);

bar_data = linspace(display_min_dB, 0, 256)';
imagesc([0 1], [display_min_dB 0], bar_data);

set(ax_bar, ...
    'YDir', 'normal', ...
    'XTick', [], ...
    'YTick', [], ...
    'Box', 'on', ...
    'LineWidth', 1.0);

colormap(ax_bar, jet(256));
caxis(ax_bar, [display_min_dB 0]);

% 上下文字说明
annotation('textbox', [0.045 0.65 0.08 0.05], ...
    'String', '功率高', ...
    'LineStyle', 'none', ...
    'FontName', 'SimSun', ...
    'FontSize', 16, ...
    'FontWeight', 'bold', ...
    'HorizontalAlignment', 'center', ...
    'VerticalAlignment', 'middle');

annotation('textbox', [0.045 0.10 0.08 0.05], ...
    'String', '功率低', ...
    'LineStyle', 'none', ...
    'FontName', 'SimSun', ...
    'FontSize', 16, ...
    'FontWeight', 'bold', ...
    'HorizontalAlignment', 'center', ...
    'VerticalAlignment', 'middle');

%% ============================================================
% 15. 保存图片
% ============================================================

output_file = '双辅助端机美化后的平滑块状功率分布_含功率示意柱.png';
print(gcf, output_file, '-dpng', '-r300');

fprintf('\n图片已经保存为：%s\n', output_file);