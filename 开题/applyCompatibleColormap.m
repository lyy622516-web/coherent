%% =========================================================
% 双端机 UHF RFID Query + 拍频合成仿真
%
% 特点：
% 1. Tari = 25 us
% 2. OOK调制深度 = 90 %
% 3. Query只在一段时间内出现，不再周期性重复
% 4. 两路Query存在时间差
% 5. 两路RF存在频差
% 6. 两路幅度不完全相等
% 7. 输出类似示波器：绿色、蓝色、红色合成波
%% =========================================================

clear;
clc;
close all;

%% ---------------------------------------------------------
% 1. 系统参数
%% ---------------------------------------------------------

fc = 922.5e6;              % 中心频率 922.5 MHz

Tari = 25e-6;              % Tari = 25 us
PW   = 10e-6;              % OOK低电平脉宽

M = 0.90;                  % 调制深度 90 %

% 两路实际幅度不完全一致
A1 = 1.00;                 % Master高电平幅度 / V
A2 = 0.75;                 % Slave高电平幅度 / V

% OOK低电平
A1_low = A1*(1-M);
A2_low = A2*(1-M);

% Query时间差
delay_query = 16.7e-6;     % 16.7 us

% 初始相位差
phi0_deg = 35;             % 可以自行修改
phi0 = deg2rad(phi0_deg);

% 三种载波频差
df_list = [500 1000 1500]; % Hz

%% ---------------------------------------------------------
% 2. 仿真时间
%% ---------------------------------------------------------

Fs = 20e6;                 % 复包络采样率20 MHz
dt = 1/Fs;

Tsim = 1.5e-3;             % 仿真1.5 ms

t = 0:dt:Tsim;

N = length(t);

%% ---------------------------------------------------------
% 3. 构造一个“类似真实Query”的PIE波形
%
% 注意：
% 这里不是为了逐bit完全复制FM13RD1616，
% 而是模拟真实的：
%
% CW -> Preamble -> Query数据 -> CW
%
%% ---------------------------------------------------------

% 先全部设置成CW高电平
m_query = ones(1,N);

% Query开始位置
t_start = 200e-6;          % 200 us开始Query

% ----------------------------------------------------------
% 一个代表性的22 bit Query
%
% 真正FM13输出bit可以后续替换为示波器/协议真实数据
% ----------------------------------------------------------

query_bits = ...
    [1 0 0 0 ...           % Query
     0 ...                 % DR
     0 0 ...               % M
     0 ...                 % TRext
     0 0 ...               % Sel
     0 0 ...               % Session
     0 ...                 % Target
     0 0 1 0 ...           % Q
     1 0 1 0 1];           % CRC-5示意

%% ---------------------------------------------------------
% 4. 生成PIE Query包络
%% ---------------------------------------------------------

current_time = t_start;

% ---------- Delimiter ----------
delimiter = 12.5e-6;

idx = (t >= current_time) & ...
      (t < current_time + delimiter);

m_query(idx) = 1-M;

current_time = current_time + delimiter;

% ---------- Preamble Data-0 ----------
idx_low = (t >= current_time) & ...
          (t < current_time + PW);

m_query(idx_low) = 1-M;

current_time = current_time + Tari;

% ---------- RTcal ----------
RTcal = 2.75*Tari;

idx_low = (t >= current_time) & ...
          (t < current_time + PW);

m_query(idx_low) = 1-M;

current_time = current_time + RTcal;

% ---------- TRcal ----------
TRcal = 1.5*RTcal;

idx_low = (t >= current_time) & ...
          (t < current_time + PW);

m_query(idx_low) = 1-M;

current_time = current_time + TRcal;

% ---------- Query 22 bit ----------
%
% 为了仿真方便：
%
% data-0 = Tari
% data-1 = 2*Tari
%

for k = 1:length(query_bits)

    bit = query_bits(k);

    % 每个PIE符号开始出现低脉冲
    idx_low = ...
        (t >= current_time) & ...
        (t < current_time + PW);

    m_query(idx_low) = 1-M;

    if bit == 0
        symbol_time = Tari;
    else
        symbol_time = 2*Tari;
    end

    current_time = current_time + symbol_time;

end

fprintf('模拟Query结束时间 = %.3f us\n', ...
        current_time*1e6);

%% ---------------------------------------------------------
% 5. 端机1 Query
%% ---------------------------------------------------------

m1 = m_query;

%% ---------------------------------------------------------
% 6. 端机2 Query加入时间延迟
%% ---------------------------------------------------------

delay_samples = round(delay_query*Fs);

m2 = ones(1,N);

if delay_samples < N

    m2(delay_samples+1:end) = ...
        m_query(1:end-delay_samples);

end

%% =========================================================
% 7. 分别仿真三种频差
%% =========================================================

for case_num = 1:length(df_list)

    df = df_list(case_num);

    %% -----------------------------------------------------
    % 两路复RF信号
    %
    % Master作为相位参考：
    % u1 = A1*m1
    %
    % Slave：
    % u2 = A2*m2*exp(jΔphi)
    %% -----------------------------------------------------

    u1 = A1 .* m1;

    delta_phi = ...
        2*pi*df*t + phi0;

    u2 = ...
        A2 .* m2 .* exp(1j*delta_phi);

    %% -----------------------------------------------------
    % 合成
    %% -----------------------------------------------------

    u_sum = u1 + u2;

    % 三路包络
    env1 = abs(u1);
    env2 = abs(u2);

    env_sum = abs(u_sum);

    %% -----------------------------------------------------
    % 为了像示波器显示RF：
    %
    % 示波器在ms时基下看不到922.5MHz周期，
    % 实际会形成一个“粗带”。
    %
    % 因此用 ±Envelope 表示RF上下边界。
    %% -----------------------------------------------------

    figure( ...
        'Position',[100 80 1450 850], ...
        'Name',['df = ',num2str(df),' Hz']);

    %% Master
    subplot(3,1,1);

    fill( ...
        [t fliplr(t)]*1e3, ...
        [env1 -fliplr(env1)], ...
        [0.2 0.8 0.2], ...
        'EdgeColor','none');

    grid on;

    ylabel('Master / V');

    title( ...
        ['Master：922.5 MHz，90% OOK']);

    xlim([0 Tsim*1e3]);

    ylim([-1.2 1.2]);

    %% Slave
    subplot(3,1,2);

    fill( ...
        [t fliplr(t)]*1e3, ...
        [env2 -fliplr(env2)], ...
        [0.2 0.4 1], ...
        'EdgeColor','none');

    grid on;

    ylabel('Slave / V');

    title( ...
        ['Slave：频差 = ',num2str(df),' Hz']);

    xlim([0 Tsim*1e3]);

    ylim([-1.2 1.2]);

    %% 合成
    subplot(3,1,3);

    fill( ...
        [t fliplr(t)]*1e3, ...
        [env_sum -fliplr(env_sum)], ...
        [1 0.25 0.25], ...
        'EdgeColor','none');

    grid on;

    xlabel('时间 / ms');

    ylabel('合成波 / V');

    title( ...
       ['两路合成：\Deltaf = ',...
       num2str(df),' Hz，',...
       '\Deltat_Q = ',...
       num2str(delay_query*1e6),...
       ' us']);

    xlim([0 Tsim*1e3]);

    ylim([-2 2]);

end

%% =========================================================
% 8. 打印理论拍频结果
%% =========================================================

fprintf('\n========== 理论结果 ==========\n');

for k = 1:length(df_list)

    df = df_list(k);

    Tbeat = 1/df;

    fprintf('\nΔf = %d Hz\n',df);

    fprintf( ...
        '拍频周期 = %.3f ms\n',...
        Tbeat*1e3);

    fprintf( ...
        '每个Tari相位变化 = %.3f deg\n',...
        360*df*Tari);

end

%% ---------------------------------------------------------
% 9. CW时理论最大/最小合成幅度
%% ---------------------------------------------------------

Emax = A1 + A2;

Emin = abs(A1-A2);

fprintf('\nCW理论最大合成幅度 = %.3f V\n',Emax);

fprintf('CW理论最小合成幅度 = %.3f V\n',Emin);