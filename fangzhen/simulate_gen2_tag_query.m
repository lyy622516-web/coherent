function result = simulate_gen2_tag_query(tx,makePlots,overrides)
% 手动双Reader/可选扫描 -> Tag包络检波 -> Gen2 Query解码，MATLAB R2016a。
% result=simulate_gen2_tag_query;
% result=simulate_gen2_tag_query(simulate_two_reader_waveform(false),true);
% tests=simulate_gen2_tag_query('test'); % 内置无图测试，不修改发射文件
% tests=simulate_gen2_tag_query('testgrid'); % 二维/噪声/重放小网格测试
% 默认不传tx：按下方参数生成波形。传入tx时直接分析该记录，不重新生成。
% 第三个参数为可选参数覆盖struct，方便无图测试，通常只需修改下方参数。
% 不模拟供电、灵敏度、回复或完整盘存状态机，不代表特定商业标签芯片。
% 来源：https://ref.gs1.org/standards/gen2/3.0.1/
% 6.3.1.2.3/.4/.8：PIE、Tari、前导/RTcal/pivot；Query命令表；Annex F CRC。
if nargin>=1 && ischar(tx) && strcmp(tx,'test')
    result=runTests(); return;
end
if nargin>=1 && ischar(tx) && strcmp(tx,'testgrid')
    result=runGridTests(); return;
end
% 重放：result=simulate_gen2_tag_query('replay',scan,[ix iy islice irepeat]);
if nargin>=1 && ischar(tx) && strcmp(tx,'replay')
    result=replayTrial(makePlots,overrides,true); return;
end
% 程序化二维扫描：scan=simulate_gen2_tag_query('grid',baseParameters,spec);
if nargin>=1 && ischar(tx) && strcmp(tx,'grid')
    result=runGrid(makePlots,overrides); return;
end
% 仅重绘已有扫描，不执行发送/接收/扫描：
% figs=simulate_gen2_tag_query('plotgrid',result.jointScan);
% 可选第三参数[横向像素数 纵向像素数]，例如[1000 800]。
if nargin>=1 && ischar(tx) && strcmp(tx,'plotgrid')
    assert(nargin>=2,'plotgrid requires an existing scan result.');
    if nargin<3, overrides=[]; end
    result=drawGrid(makePlots,overrides); return;
end
if nargin<2, makePlots=true; end
if nargin<3, overrides=struct(); end

%% ===== 1. 手动发射参数：改这里，然后直接运行 =====
p.readerCount=2;           % 1=单Reader；2=双Reader；默认不运行自动扫描
p.delay2=4000e-9;            % 第二路命令相对第一路时延，秒；正晚负早
p.fc1=922.125e6;           % 第一路实际RF载波，Hz
p.fc2=922.125e6;           % 第二路实际RF载波，Hz
p.phase1=0;               % 第一路初相，rad；pi/2=90度
p.phase2=0;               % 第二路初相，rad；pi=180度
p.amplitude1=1;           % 第一路归一化幅度
p.amplitude2=1;           % 第二路归一化幅度；0表示该路无信号
% 初相统一参考第一路delimiter开始的t=0，命令时延不会自动变成载波相移。
p.Fs=100e6;               % 整帧包络采样率，10ns一个采样点，不是RF采样率
p.referenceFreq=922.125e6; % 复包络数学参考频率，不是Tag解调本振
p.viewLO=922.5e6;         % 仅用于显示IF振荡；不参与Tag判决
p.cwBefore=400e-6; p.cwAfter=100e-6; % 自动覆盖完整两路帧前后CW

%% ===== 2. PIE调制参数：沿用原发射脚本的profile7方案 =====
p.Tari=25e-6; p.PW=12.5e-6;
p.RTcal=70e-6; p.TRcal=133333e-9;
p.delimiter=12.5e-6;
p.modDepth=.90;            % (A-B)/A；低幅度自动为高幅度的10%
p.riseTime=7.5e-6; p.fallTime=7.5e-6; % 秒，10%-90%时间；可写成0.3*p.Tari
p.queryPayload='10001101000000100'-'0'; % 17位，CRC5自动追加，不由Tag读取

%% ===== 3. Tag检波参数：工程行为假设，不是芯片确定电路 =====
p.filterEnabled=true;
p.lpfCutoff=200e3;         % 整流/检波包络等效值的一阶因果低通，Hz
p.rfWindow=200e-9;        % 真实RF局部展示窗口；不对整帧生成GHz采样数据
p.thresholdFraction=0.5;  % 整个接收记录的高低值之间的阈值比例
p.hysteresisFraction=0;   % 滞回全宽/(高-低)，例如0.04，默认关闭
p.minContrast=0.03;       % 相对包络对比度下限，工程假设而非灵敏度
p.zeroAmplitude=1e-12;    % 归一化幅度的数值零门限，非硬件灵敏度
p.numericToleranceSamples=2; % 时长数值容差，以输入采样间隔为单位
p.pivotAmbiguitySamples=1;   % 距pivot一个采样间隔内标为不确定
p.maxCandidates=2000;    % 异常多边沿时保护；达到上限明确告警
p.displayStart=[];       % 秒，[]从输入起点开始
p.displayTime=[];        % 秒，[]显示到输入末端；不改变接收/解码范围
p.verbose=true;
p.noiseEnabled=true;    % 检波前复高斯白噪声；不是相干解调
p.SNR_dB=30;             % 相对启用链路非相干CW功率和，离散采样带宽内定义
p.noiseSeed=1;           % 固定种子，可复现；不改变全局随机数状态
p.scanRepeats=20;        % 仅有噪声扫描重复；无噪声自动一次
p.maxScanTrials=5000000;  % 接收试验总数上限，超限停止而非抽样
p.allowScanEntry=true;   % 内部重放自动设false，防止已取消注释的扫描再次启动

keys=fieldnames(overrides);
for k=1:numel(keys)
    assert(isfield(p,keys{k}),'Unknown receiver parameter.');
    p.(keys{k})=overrides.(keys{k});
end
if nargin<1 || isempty(tx), tx=makeTransmitter(p); end
assert(isstruct(tx) && all(isfield(tx,{'t','iq1','iq2'})),'Input requires t, iq1, iq2.');
t=double(tx.t(:).'); z1=tx.iq1(:).'; z2=tx.iq2(:).';
assert(numel(t)>=3 && numel(t)==numel(z1) && numel(t)==numel(z2));
assert(all(isfinite(t)) && all(isfinite(z1)) && all(isfinite(z2)));
dt=median(diff(t));
assert(dt>0 && max(abs(diff(t)-dt))<dt*1e-5,'Input must have uniform increasing time.');
validateReceiver(p,dt);
if p.readerCount==1, z2=zeros(size(z2)); tx.iq2=z2; end
% 接收器只能看到合成波形，不获得各路包络、发射参数、bit或符号位置。
[received,noisePower]=addNoise(z1,z2,p,tx);
% 接收函数仅获得接收参数，连发送时序字段也不传入。
rxNames={'filterEnabled','lpfCutoff','thresholdFraction','hysteresisFraction', ...
    'minContrast','zeroAmplitude','numericToleranceSamples','pivotAmbiguitySamples','maxCandidates'};
receiver=struct();
for k=1:numel(rxNames), receiver.(rxNames{k})=p.(rxNames{k}); end
r=receiveTag(t,received,receiver);
result=r; result.parameters=p; result.t=t; result.Fs=1/dt;
result.receivedIQ=received; result.cleanEnvelope=abs(z1+z2);
result.noisePower=noisePower;
result.txBits=[]; result.matchesTx=NaN; result.bitErrorCount=NaN;
result.missingBitCount=max(0,22-numel(r.rxBits));
result.ambiguousBitCount=sum(~isfinite(r.rxBits));
result.comparableBitErrors=NaN; result.comparedBitCount=0;
% 解码完成后才评分：发送真值从未传入receiveTag/parseQuery。
if isfield(tx,'queryBits')
    truth=double(tx.queryBits(:).');
    if numel(truth)==22 && all(truth==0 | truth==1)
        result.txBits=truth;
        count=min(22,numel(r.rxBits)); valid=isfinite(r.rxBits(1:count));
        result.comparedBitCount=sum(valid);
        if any(valid)
            received=r.rxBits(1:count); target=truth(1:count);
            result.comparableBitErrors=sum(received(valid)~=target(valid));
        end
        if numel(r.rxBits)==22 && all(isfinite(r.rxBits))
            result.bitErrorCount=sum(r.rxBits~=truth);
            result.matchesTx=(result.bitErrorCount==0);
        end
    end
end
result.figures=[];
result.figure=[];
if p.verbose, printResult(result); end
if makePlots
    result.figures=drawResults(tx,result); result.figure=result.figures{1};
end

%% ===== 4. 可选自动扫描：默认全部注释，不会自动运行 =====
if makePlots && p.allowScanEntry % 扫描逐点与重放都禁止再次启动扫描
% 二维扫描：取消下面spec定义和result.jointScan调用前的%，其余保持注释。
% 轴配置为 参数名/起点/终点/步长；相差用度，其余使用SI单位。
% spec.x=struct('parameter','delay2','start',-10e-6,'stop',10e-6,'step',1000e-9);
% spec.y=struct('parameter','phaseDifferenceDeg','start',-180,'stop',180,'step',1);
spec.makePlots=true;
% 第三参数切片：下面slice这一行保持注释则只有一个平面。
% spec.slice=struct('parameter','frequencyDifference','values',[-1000 0 1000]);
% result.jointScan=runGrid(p,spec);
% 例：查看第10个x、第2个y、第1个切片、第3次噪声试验：
% replay=simulate_gen2_tag_query('replay',result.jointScan,[10 2 1 3]);
% SNR扫描必须先设置p.noiseEnabled=true。图中的比例分母为实际有效重复次数。
% 默认二维无噪声12525次，有噪声20次重复为250500次。
% 再启用三个切片为751500次，超过默认上限；须缩小网格/重复数或明确调高上限。
% 单因素带噪声的全部试验保存在result.delayScan.detail，重放时传这个detail。
% 149-164单因素扫描使用：取消所需参数数组和runSweep调用两行前面的%，再运行本文件。我建议每次运行一个参数
% 每项扫描独立：只改该参数，其余保持上方手动设置，不重置到理想值。
% 单位注意：下面相差用度，频差/绝对频率用Hz，时延用秒。
% readerCount必须为2；不支持传入固定tx后再扫，扫描会按上方p重新生成。
% 扫描约每5%输出进度；不逐点绘图。可按Ctrl+C终止，或先缩小范围。
% 多段同时启用是分别扫描，不是多参数组合；不建议一次启动全部7924点。
%
delayValues=(-1000:1000)*10e-9;    % -10~10us，10ns一步
result.delayScan=runSweep(p,'delay2',delayValues,makePlots);

% phaseValues=(-360:360)*0.5;        % -180~180度，0.5度一步，共721点
% result.phaseScan=runSweep(p,'phaseDifferenceDeg',phaseValues,makePlots);
% 
% freqOffsetValues=(-1000:1000)*10;  % -10~10kHz，10Hz一步，共2001点
% result.frequencyScan=runSweep(p,'frequencyDifference',freqOffsetValues,makePlots);
% 
% amplitudeRatios=(0:200)*0.01;     % A2/A1=0~2，0.01一步，共201点；A1必须>0
% result.amplitudeScan=runSweep(p,'amplitudeRatio',amplitudeRatios,makePlots);
% 
% fc1Values=p.fc1+(-1000:1000)*10;  % 第一路绝对频率，10Hz一步，第二路不变
% result.fc1Scan=runSweep(p,'fc1',fc1Values,makePlots);
% fc2Values=p.fc2+(-1000:1000)*10;  % 第二路绝对频率，10Hz一步，第一路不变
% result.fc2Scan=runSweep(p,'fc2',fc2Values,makePlots);
% 10ns是数值扫描分辨率，不是硬件容限精度。扫描结果只对应本Tag模型。
end
end

function tx=makeTransmitter(p)
% 与simulate_two_reader_waveform的PIE和三次平滑公式一致；此处独立生成，不写原文件。
values=[p.fc1 p.fc2 p.phase1 p.phase2 p.amplitude1 p.amplitude2 p.delay2 p.Fs p.referenceFreq];
assert(all(isfinite(values)) && p.Fs>0 && min(p.fc1,p.fc2)>0);
assert(p.amplitude1>=0 && p.amplitude2>=0 && p.modDepth>=0 && p.modDepth<=1);
assert(p.cwBefore>=0 && p.cwAfter>=0);
assert(p.Tari>=6.25e-6 && p.Tari<=25e-6 && p.PW>0 && p.PW<p.Tari);
assert(p.RTcal>=2.5*p.Tari && p.RTcal<=3*p.Tari);
assert(p.TRcal>=1.1*p.RTcal && p.TRcal<=3*p.RTcal);
assert(p.delimiter>0 && p.riseTime>=0 && p.fallTime>=0);
assert(max(p.riseTime,p.fallTime)<=.33*p.Tari);
assert(numel(p.queryPayload)==17 && all(p.queryPayload==0 | p.queryPayload==1));
assert(isequal(p.queryPayload(1:4),[1 0 0 0]),'Query command must be 1000.');
assert(max(abs([p.fc1 p.fc2]-p.referenceFreq))<p.Fs/2,'Envelope frequency outside sampled bandwidth.');
bits=[p.queryPayload queryCRC(p.queryPayload)];
Ts=[p.Tari p.RTcal p.TRcal p.Tari+bits*(p.RTcal-2*p.Tari)];
dur=p.delimiter; levels=1-p.modDepth;
for T=Ts, dur=[dur T-p.PW p.PW]; levels=[levels 1 1-p.modDepth]; end %#ok<AGROW>
events=[0 cumsum(dur)]; levels=[levels 1];
fraction=2*sin(asin(.8)/3);
rise=p.riseTime/fraction; fall=p.fallTime/fraction;
assert((rise+fall)/2<=min(dur),'Edge spans overlap: reduce rise/fall fractions or change PW.');
delay=p.delay2; a2=p.amplitude2;
if p.readerCount==1, delay=0; a2=0; end
start=min(0,delay)-p.cwBefore; stop=events(end)+max(0,delay)+p.cwAfter;
N=ceil((stop-start)*p.Fs)+1; assert(N<=5e6,'Too many envelope samples.');
t=start+(0:N-1)/p.Fs;
env=@(tt) transmitEnvelope(tt,events,levels,rise,fall);
iq1=p.amplitude1*env(t).*exp(1i*(2*pi*(p.fc1-p.referenceFreq)*t+p.phase1));
iq2=a2*env(t-delay).*exp(1i*(2*pi*(p.fc2-p.referenceFreq)*t+p.phase2));
tx=struct('t',t,'iq1',iq1,'iq2',iq2,'queryBits',bits,'parameters',p);
tx.parameters.fLO=p.referenceFreq;
tx.symbolStart=p.delimiter+[0 cumsum(Ts(1:end-1))]; tx.symbolEnd=tx.symbolStart+Ts;
tx.symbolDurations=Ts;
tx.symbolNames=[{'Data-0','RTcal','TRcal'},arrayfun(@(k)sprintf('Q%d=%d',k,bits(k)),1:22,'UniformOutput',false)];
tx.frameDuration=events(end);
tx.rf1=@(tt) p.amplitude1*env(tt).*cos(2*pi*p.fc1*tt+p.phase1);
tx.rf2=@(tt) a2*env(tt-delay).*cos(2*pi*p.fc2*tt+p.phase2);
end

function a=transmitEnvelope(t,events,levels,rise,fall)
a=ones(size(t)); previous=1;
for k=1:numel(events)
    change=levels(k)-previous;
    if change~=0
        width=fall; if change>0, width=rise; end
        if width==0
            step=double(t>=events(k));
        else
            u=max(0,min(1,(t-events(k))/width+.5)); step=u.^2.*(3-2*u);
        end
        a=a+change*step;
    end
    previous=levels(k);
end
end

function cfg=scanParameter(base,field,value)
cfg=applyAxes(base,{field},value);
end

function cfg=applyAxes(base,names,values)
% 直接参数先赋值，派生量随后计算；轴顺序不会改变语义。
direct={'delay2','fc1','fc2','phase1','phase2','amplitude1','amplitude2', ...
    'Tari','RTcal','TRcal','PW','delimiter','modDepth','riseTime','fallTime', ...
    'lpfCutoff','thresholdFraction','hysteresisFraction','SNR_dB'};
derived={'frequencyDifference','phaseDifferenceDeg','amplitudeRatio'};
targets={'fc2','phase2','amplitude2'}; assigned=names;
for k=1:numel(names)
    assert(any(strcmp(names{k},[direct derived])),'Unsupported scan parameter.');
    j=find(strcmp(names{k},derived)); if ~isempty(j), assigned{k}=targets{j}; end
end
assert(numel(unique(assigned))==numel(assigned),'Conflicting scan axes control the same parameter.');
assert(~any(strcmp(names,'SNR_dB')) || base.noiseEnabled,'Enable noise before scanning SNR.');
cfg=base;
for k=1:numel(names)
    if any(strcmp(names{k},direct)), cfg.(names{k})=values(k); end
end
for k=1:numel(names)
    switch names{k}
        case 'frequencyDifference', cfg.fc2=cfg.fc1+values(k);
        case 'phaseDifferenceDeg', cfg.phase2=cfg.phase1+values(k)*pi/180;
        case 'amplitudeRatio'
            assert(cfg.amplitude1>0 && values(k)>=0,'Amplitude ratio requires A1>0 and ratio>=0.');
            cfg.amplitude2=cfg.amplitude1*values(k);
    end
end
end

function [z,power]=addNoise(z1,z2,p,tx)
z=z1+z2; power=0;
if ~p.noiseEnabled, return; end
% 外部记录优先读取其幅度元数据；缺少时由各路峰值估计CW幅度，不用合成峰值。
a=[max(abs(z1)) max(abs(z2))];
if isfield(tx,'parameters') && all(isfield(tx.parameters,{'amplitude1','amplitude2'}))
    a=[tx.parameters.amplitude1 tx.parameters.amplitude2];
end
if p.readerCount==1, a(2)=0; end
power=sum(a.^2)*10^(-p.SNR_dB/10);
assert(isfinite(power) && power>=0,'Invalid noise power.');
stream=RandStream('mt19937ar','Seed',p.noiseSeed);
z=z+sqrt(power/2)*(randn(stream,size(z))+1i*randn(stream,size(z)));
end

function values=axisValues(axis,limit)
if isfield(axis,'values')
    values=axis.values(:).';
    assert(~isempty(values) && all(isfinite(values)) && numel(values)<=limit);
    return;
end
assert(all(isfield(axis,{'parameter','start','stop','step'})),'Axis requires parameter/start/stop/step.');
v=[axis.start axis.stop axis.step]; assert(all(isfinite(v)) && numel(v)==3);
assert(axis.step>0 && axis.stop>=axis.start,'Axis step must be positive and stop>=start.');
q=(axis.stop-axis.start)/axis.step; count=floor(q+16*eps(max(1,q)))+1;
assert(count<=limit,'Axis exceeds trial limit; reduce range or increase step.');
values=axis.start+(0:count-1)*axis.step;
fprintf('AXIS %s: %d points, actual [%g, %g], step=%g\n',axis.parameter,count,values(1),values(end),axis.step);
end

function validateScenario(p)
% 轻量预检，不生成整帧数组；只把这些配置错误分类为参数无效。
validateReceiver(p,1/p.Fs);
v=[p.Fs p.fc1 p.fc2 p.phase1 p.phase2 p.amplitude1 p.amplitude2 p.delay2 ...
    p.Tari p.RTcal p.TRcal p.PW p.delimiter p.modDepth p.riseTime p.fallTime p.cwBefore p.cwAfter];
assert(all(isfinite(v)) && p.Fs>0 && min(p.fc1,p.fc2)>0,'Nonfinite or invalid transmitter setting.');
assert(min(p.amplitude1,p.amplitude2)>=0 && p.cwBefore>=0 && p.cwAfter>=0);
if p.noiseEnabled
    power=(p.amplitude1^2+p.amplitude2^2)*10^(-p.SNR_dB/10);
    assert(isfinite(power),'SNR/amplitude produces nonfinite noise power.');
end
assert(p.Tari>=6.25e-6 && p.Tari<=25e-6,'Tari outside model range.');
assert(p.RTcal>=2.5*p.Tari && p.RTcal<=3*p.Tari,'Invalid RTcal/Tari.');
assert(p.TRcal>=1.1*p.RTcal && p.TRcal<=3*p.RTcal,'Invalid TRcal/RTcal.');
assert(p.PW>0 && p.PW<p.Tari && p.delimiter>0 && p.modDepth>=0 && p.modDepth<=1);
assert(min(p.riseTime,p.fallTime)>=0 && max(p.riseTime,p.fallTime)<=.33*p.Tari,'Invalid edge time.');
span=(p.riseTime+p.fallTime)/(2*2*sin(asin(.8)/3));
assert(span<=min([p.delimiter p.PW p.Tari-p.PW]),'Edge spans overlap.');
assert(max(abs([p.fc1 p.fc2]-p.referenceFreq))<p.Fs/2,'Envelope aliasing.');
assert(numel(p.queryPayload)==17 && all(p.queryPayload==0 | p.queryPayload==1));
assert(isequal(p.queryPayload(1:4),[1 0 0 0]),'Query command must be 1000.');
bits=[p.queryPayload queryCRC(p.queryPayload)];
frame=p.delimiter+p.Tari+p.RTcal+p.TRcal+sum(p.Tari+bits*(p.RTcal-2*p.Tari));
assert(ceil((frame+abs(p.delay2)+p.cwBefore+p.cwAfter)*p.Fs)+1<=5e6,'Too many envelope samples.');
end

function scan=runGrid(base,spec)
validateReceiver(base,1/base.Fs);
assert(base.readerCount==2,'Joint scans require two readers.');
x=axisValues(spec.x,base.maxScanTrials); y=axisValues(spec.y,base.maxScanTrials);
names={spec.x.parameter,spec.y.parameter}; slices=0;
if isempty(spec.y.parameter), names=names(1); end
if isfield(spec,'slice')
    names{3}=spec.slice.parameter; slices=spec.slice.values;
    assert(isvector(slices) && ~isempty(slices) && all(isfinite(slices)));
end
% 预先检查名称和冲突；数值有效性逐组合检查。
probe=x(1); if numel(names)>=2, probe(2)=y(1); end
if numel(names)==3, probe(3)=slices(1); end
% 使用安全的幅度比检查值，避免把单个无效组合当成全局配置错误。
probeBase=base; probeBase.amplitude1=max(base.amplitude1,1);
check=probe; check(strcmp(names,'amplitudeRatio'))=1;
check(strcmp(names,'amplitude1'))=1; applyAxes(probeBase,names,check);
R=1; if base.noiseEnabled, R=base.scanRepeats; end
dims=[numel(y) numel(x) numel(slices)]; G=prod(dims);
assert(G*R<=base.maxScanTrials,'Trial limit exceeded; reduce grid/repeats or explicitly increase maxScanTrials.');
fprintf('GRID %d combinations x %d repeats = %d trials (preflight first).\n',G,R,G*R);
scan=struct('baseParameters',base,'spec',spec,'x',x,'y',y,'slices',slices,'names',{names}, ...
    'dims',dims,'repeats',R,'elapsedSeconds',0,'figures',{{}}, ...
    'noiseDefinition','Pre-detector complex AWGN; reference=sum(active CW amplitudes squared); sampled bandwidth');
scan.valid=false(G,1); scan.invalidReason=cell(G,1);
timer=tic;
for g=1:G
    try
        cfg=gridConfig(scan,g); validateScenario(cfg); scan.valid(g)=true;
    catch err
        scan.invalidReason{g}=err.message;
    end
end
if ~any(scan.valid), error('All combinations invalid: %s',scan.invalidReason{1}); end
% 编码：RX -1=缺失，-2=歧义；状态见stageNames。每行对应一次试验。
T=G*R; scan.rxBits=repmat(int8(-1),T,22); scan.seed=zeros(T,1,'uint32');
scan.accepted=false(T,1); scan.crcChecked=false(T,1); scan.crcOK=false(T,1); scan.correct=false(T,1);
scan.bitErrors=NaN(T,1); scan.missing=zeros(T,1,'uint8'); scan.ambiguous=zeros(T,1,'uint8');
scan.stageNames={'invalid','signal','delimiter','preamble','bits','fields','crc','accepted','other'};
scan.stage=ones(T,1,'uint8'); scan.validTrials=zeros(G,1);
nextPercent=0;
for g=1:G
    if scan.valid(g)
        cfg=gridConfig(scan,g); cfg.verbose=false;
        for rep=1:R
            row=(g-1)*R+rep;
            cfg.noiseSeed=mod(double(base.noiseSeed)+row-1,2^32);
            scan.seed(row)=uint32(cfg.noiseSeed);
            r=simulate_gen2_tag_query([],false,cfg);
            n=numel(r.rxBits); b=r.rxBits; b(~isfinite(b))=-2;
            scan.rxBits(row,1:n)=int8(b); scan.accepted(row)=r.queryAccepted;
            scan.crcChecked(row)=r.crcChecked; scan.crcOK(row)=r.crcChecked && r.crcOK;
            scan.correct(row)=r.queryAccepted && r.crcOK && r.matchesTx==1;
            scan.bitErrors(row)=r.bitErrorCount; scan.missing(row)=r.missingBitCount;
            scan.ambiguous(row)=r.ambiguousBitCount;
            j=find(strcmp(r.stage,scan.stageNames),1); if isempty(j), j=numel(scan.stageNames); end
            scan.stage(row)=uint8(j); clear r;
        end
        scan.validTrials(g)=R;
    end
    percent=floor(100*g/G);
    if percent>=nextPercent || g==G
        fprintf('GRID %d/%d (%d%%), %.1fs\n',g,G,percent,toc(timer));
        nextPercent=5*(floor(percent/5)+1);
    end
end
fields={'correct','accepted','crcOK','missing','ambiguous'};
for k=1:numel(fields)
    a=mean(reshape(double(scan.(fields{k})),R,G),1).'; a(~scan.valid)=NaN;
    scan.([fields{k} 'Mean'])=reshape(a,dims);
end
scan.stageCounts=zeros(G,numel(scan.stageNames));
for j=1:numel(scan.stageNames)
    scan.stageCounts(:,j)=sum(reshape(scan.stage==j,R,G),1).';
end
scan.stageCounts(~scan.valid,:)=0; % 无效配置不是接收试验失败
[scan.dominantStage,scan.dominantStageFraction,scan.stageTie,scan.stageMapNames]=stageSummary(scan);
scan.elapsedSeconds=toc(timer);
if ~isfield(spec,'makePlots') || spec.makePlots, scan.figures=drawGrid(scan); end
end

function cfg=gridConfig(scan,g)
[iy,ix,is]=ind2sub(scan.dims,g); values=[scan.x(ix) scan.y(iy)];
if numel(scan.names)==1, values=values(1); end
if numel(scan.names)==3, values(3)=scan.slices(is); end
cfg=applyAxes(scan.baseParameters,scan.names,values);
end

function r=replayTrial(scan,index,makePlots)
assert(numel(index)==4 && all(index==floor(index)) && all(index>=1));
ix=index(1); iy=index(2); is=index(3); rep=index(4);
assert(ix<=scan.dims(2) && iy<=scan.dims(1) && is<=scan.dims(3) && rep<=scan.repeats);
g=sub2ind(scan.dims,iy,ix,is); assert(scan.valid(g),'Cannot replay invalid parameters.');
cfg=gridConfig(scan,g); cfg.noiseSeed=double(scan.seed((g-1)*scan.repeats+rep));
cfg.verbose=makePlots; cfg.allowScanEntry=false;
r=simulate_gen2_tag_query([],makePlots,cfg);
end

function [codes,fraction,tied,labels]=stageSummary(scan)
% 显示编号与内部stage索引分离；并列众数取较小显示编号，不掩盖并列标记。
labels={'accepted','signal','delimiter','preamble','bits','fields','crc','other'};
counts=zeros(numel(scan.valid),numel(labels));
for k=1:numel(labels)
    j=find(strcmp(scan.stageNames,labels{k}),1);
    if ~isempty(j), counts(:,k)=scan.stageCounts(:,j); end
end
[largest,index]=max(counts,[],2);
codes=double(index)-1; fraction=NaN(size(codes));
valid=scan.valid & scan.validTrials>0;
fraction(valid)=largest(valid)./scan.validTrials(valid);
tied=sum(bsxfun(@eq,counts,largest),2)>1 & valid;
codes(~valid)=NaN;
codes=reshape(codes,scan.dims); fraction=reshape(fraction,scan.dims);
tied=reshape(tied,scan.dims);
end

function figs=drawGrid(scan,displaySize)
% 仅显示分辨率，不是扫描点数，不改变统计或第五张离散阶段图。
if nargin<2 || isempty(displaySize), displaySize=[800 600]; end
assert(isnumeric(displaySize) && numel(displaySize)==2 && all(isfinite(displaySize)) && ...
    all(displaySize>=2) && all(displaySize==floor(displaySize)) && prod(displaySize)<=4e6, ...
    'Display size must be [Nx Ny], integer >=2, at most 4 million pixels.');
figs=cell(1,numel(scan.slices));
[stageMap,~,ties,stageLabels]=stageSummary(scan); % 也可绘制已有stageCounts的旧结果
fields={'correctMean','acceptedMean','crcOKMean'};
labels={'完整正确解码比例','Query接受比例','CRC通过比例'};
for s=1:numel(scan.slices)
    figs{s}=figure('Color','w','Name',sprintf('Joint scan slice %d',s),'Position',[60 40 1400 950]);
    for k=1:4
        ax=subplot(3,2,k);
        if k<=3, a=scan.(fields{k}); a=a(:,:,s); label=labels{k};
        else
            a=scan.missingMean(:,:,s)+scan.ambiguousMean(:,:,s); label='平均缺失+歧义位数';
        end
        % a为局部副本；原始scan统计矩阵始终不覆盖。
        valid=reshape(scan.valid,scan.dims); a(~valid(:,:,s))=NaN;
        xx=scan.x; yy=scan.y; shown=a;
        displayNote='原始显示（轴不足两点或坐标不严格递增）';
        if numel(xx)>=2 && numel(yy)>=2 && all(diff(xx)>0) && all(diff(yy)>0)
            xFine=linspace(xx(1),xx(end),displaySize(1));
            yFine=linspace(yy(1),yy(end),displaySize(2));
            [Xq,Yq]=meshgrid(xFine,yFine);
            shown=interp2(xx,yy,a,Xq,Yq,'linear',NaN);
            % 不跨无效节点填色：任何参与插值的无效权重使该像素透明。
            support=interp2(xx,yy,double(isfinite(a)),Xq,Yq,'linear',0);
            shown(support<1-8*eps)=NaN;
            xx=xFine; yy=yFine;
            displayNote='显示插值，统计基于原始网格';
        end
        imagesc(xx,yy,shown,'AlphaData',isfinite(shown)); set(ax,'YDir','normal','Color',[.6 .6 .6]);
        colorbar;
        if k<=3
            caxis([0 1]);
        else
            caxis([0 22]);
        end
        xlabel([scan.names{1} ' (SI; phaseDifferenceDeg=degree)'],'Interpreter','none');
        ylabel([scan.names{2} ' (SI; phaseDifferenceDeg=degree)'],'Interpreter','none');
        sliceLabel='无第三参数';
        if numel(scan.names)==3, sliceLabel=sprintf('%s=%g',scan.names{3},scan.slices(s)); end
        title(sprintf('%s；%s\n%s；每点%d次；灰色=无效/缺失', ...
            label,sliceLabel,displayNote,scan.repeats),'Interpreter','none');
        set(ax,'FontName','Microsoft YaHei','FontSize',10);
    end
    % 第五图跨底部两列，离散色标，不使用连续成功率色标。
    ax=subplot(3,2,[5 6]); a=stageMap(:,:,s);
    imagesc(scan.x,scan.y,a,'AlphaData',isfinite(a));
    set(ax,'YDir','normal','Color',[.6 .6 .6],'FontName','Microsoft YaHei','FontSize',10);
    colors=[.2 .7 .3; .15 .15 .15; .3 .5 .9; .95 .6 .15; ...
        .7 .3 .8; .1 .7 .75; .85 .2 .2; .55 .4 .25];
    colormap(ax,colors); caxis([-.5 7.5]);
    cb=colorbar; tickLabels=cell(1,8);
    for j=1:8, tickLabels{j}=sprintf('%d %s',j-1,stageLabels{j}); end
    set(cb,'Ticks',0:7,'TickLabels',tickLabels);
    xlabel([scan.names{1} ' (SI; phaseDifferenceDeg=degree)'],'Interpreter','none');
    ylabel([scan.names{2} ' (SI; phaseDifferenceDeg=degree)'],'Interpreter','none');
    tieCount=nnz(ties(:,:,s));
    title(sprintf(['接收/失败阶段众数；%s；灰色=无效配置\n' ...
        '每点%d次；并列%d点，取较小编号；accepted仅表示模型接受，TX一致性看左上图'], ...
        sliceLabel,scan.repeats,tieCount),'Interpreter','none');
end
end

function scan=runSweep(base,field,values,makePlot)
assert(base.readerCount==2,'Set readerCount=2 for two-reader scans.');
assert(isvector(values) && ~isempty(values) && all(isfinite(values)));
spec.x=struct('parameter',field,'values',values);
spec.y=struct('parameter','','values',0); spec.makePlots=false;
detail=runGrid(base,spec); R=detail.repeats; N=numel(values); first=1:R:N*R;
scan=struct('parameter',field,'values',values,'baseParameters',base, ...
    'elapsedSeconds',detail.elapsedSeconds,'figure',[],'detail',detail);
% 兼容原无噪声字段：逐点字段显示第一次试验，统计曲线使用全部重复。
scan.rxBits=double(detail.rxBits(first,:)); scan.rxBits(scan.rxBits<0)=NaN;
scan.queryAccepted=detail.accepted(first).'; scan.crcOK=detail.crcOK(first).';
scan.crcChecked=detail.crcChecked(first).'; scan.bitErrorCount=detail.bitErrors(first).';
scan.matchesTx=double(scan.bitErrorCount==0); scan.matchesTx(isnan(scan.bitErrorCount))=NaN;
scan.missingBitCount=double(detail.missing(first)).'; scan.ambiguousBitCount=double(detail.ambiguous(first)).';
scan.stage=detail.stageNames(double(detail.stage(first)));
scan.correctRate=detail.correctMean(:).'; scan.acceptRate=detail.acceptedMean(:).';
scan.crcRate=detail.crcOKMean(:).';
if makePlot
    f=figure('Color','w','Name',['Scan ' field],'Position',[100 100 1200 700]); scan.figure=f;
    x=values; unit=field;
    if strcmp(field,'delay2'), x=x*1e6; unit='时延 (us)'; end
    if strcmp(field,'phaseDifferenceDeg'), unit='相差 (degree)'; end
    if strcmp(field,'frequencyDifference'), x=x/1e3; unit='频差 (kHz)'; end
    if strcmp(field,'amplitudeRatio'), unit='幅度比 A2/A1'; end
    if any(strcmp(field,{'fc1','fc2'})), x=x/1e6; unit=[field ' (MHz)']; end
    ax=subplot(2,1,1); plot(x,scan.acceptRate,'.-'); hold on;
    plot(x,scan.crcRate,':'); plot(x,scan.correctRate,'--'); styleAxes(ax);
    legend('Query接受','CRC通过','TX/RX一致'); ylim([-.1 1.2]); xlabel(unit);
    title(sprintf('单因素扫描：%d点，每点%d次，%.1fs；其他参数保持手动设置',N,R,scan.elapsedSeconds));
    ax=subplot(2,1,2); plot(x,detail.missingMean(:),'--'); hold on;
    plot(x,detail.ambiguousMean(:),':'); styleAxes(ax);
    legend('平均缺失位数','平均歧义位数'); xlabel(unit); ylabel('位数');
    title('失败区可能不连续；此扫描不是硬件容限保证');
end
end

function validateReceiver(p,dt)
assert(isscalar(p.noiseEnabled) && any(p.noiseEnabled==[0 1]));
assert(isscalar(p.SNR_dB) && isfinite(p.SNR_dB));
assert(isscalar(p.noiseSeed) && p.noiseSeed>=0 && p.noiseSeed<2^32 && p.noiseSeed==floor(p.noiseSeed));
assert(isscalar(p.scanRepeats) && isfinite(p.scanRepeats) && p.scanRepeats>=1 && p.scanRepeats==floor(p.scanRepeats));
assert(isscalar(p.maxScanTrials) && isfinite(p.maxScanTrials) && p.maxScanTrials>=1 && p.maxScanTrials==floor(p.maxScanTrials));
assert(isscalar(p.readerCount) && any(p.readerCount==[1 2]));
assert(isempty(p.rfWindow) || (isscalar(p.rfWindow) && isfinite(p.rfWindow) && p.rfWindow>0));
assert(isscalar(p.filterEnabled) && any(p.filterEnabled==[0 1]));
assert(isscalar(p.lpfCutoff) && isfinite(p.lpfCutoff) && p.lpfCutoff>0 && p.lpfCutoff<.5/dt);
assert(isscalar(p.thresholdFraction) && p.thresholdFraction>0 && p.thresholdFraction<1);
assert(isscalar(p.hysteresisFraction) && p.hysteresisFraction>=0 && ...
    p.hysteresisFraction<2*min(p.thresholdFraction,1-p.thresholdFraction));
assert(p.minContrast>0 && p.minContrast<1 && isfinite(p.zeroAmplitude) && p.zeroAmplitude>=0);
assert(isfinite(p.numericToleranceSamples) && p.numericToleranceSamples>=0);
assert(isfinite(p.pivotAmbiguitySamples) && p.pivotAmbiguitySamples>=0);
assert(p.maxCandidates>=1 && p.maxCandidates==floor(p.maxCandidates));
assert(isempty(p.displayStart) || (isscalar(p.displayStart) && isfinite(p.displayStart)));
assert(isempty(p.displayTime) || (isscalar(p.displayTime) && isfinite(p.displayTime) && p.displayTime>0));
end

function r=receiveTag(t,z,p)
dt=median(diff(t)); raw=abs(z);
% Tag整流/检波的包络等效模型：忽略RF高频纹波，不配置Tag相干本振。
e=raw;
if p.filterEnabled
    beta=exp(-2*pi*p.lpfCutoff*dt);
    e=filter(1-beta,[1 -beta],raw,beta*raw(1));
end
r=struct('queryAccepted',false,'crcOK',false,'crcChecked',false,'rxBits',[], ...
    'fields',struct(),'stage','signal','message','','failureTime',NaN, ...
    'Tari',NaN,'RTcal',NaN,'TRcal',NaN,'pivot',NaN,'delimiterWidth',NaN, ...
    'bitDurations',[],'bitIntervals',[],'preambleBounds',[], ...
    'rawEnvelope',raw,'filteredEnvelope',e,'logic',false(size(t)), ...
    'threshold',NaN,'thresholdLow',NaN,'thresholdHigh',NaN, ...
    'riseTimes',[],'fallTimes',[],'candidates',[],'candidateLimitReached',false, ...
    'symbolTimingConsistent',NaN,'lowPulseWidths',[],'lowPulseIntervals',[]);
high=max(e); low=min(e); r.highEstimate=high; r.lowEstimate=low;
if high<=p.zeroAmplitude
    r.message='无有效幅度：数值零或完全相消（非硬件灵敏度判断）'; return;
end
if (high-low)/high<p.minContrast
    r.message='包络对比度不足：无调制、相消或记录被截断'; return;
end
span=high-low; r.threshold=low+p.thresholdFraction*span;
r.thresholdLow=r.threshold-p.hysteresisFraction*span/2;
r.thresholdHigh=r.threshold+p.hysteresisFraction*span/2;
[logic,rise,fall]=compareEnvelope(t,e,r.threshold,r.thresholdLow,r.thresholdHigh);
r.logic=logic; r.riseTimes=rise; r.fallTimes=fall;
% 只配对完整下降/上升，记录起点已经为低时不虚构下降沿。
fallStart=[]; riseEnd=[]; j=1;
for k=1:numel(rise)
    while j<numel(fall) && fall(j+1)<rise(k), j=j+1; end
    if j<=numel(fall) && fall(j)<rise(k) && (isempty(riseEnd) || fall(j)>riseEnd(end))
        fallStart(end+1)=fall(j); riseEnd(end+1)=rise(k); %#ok<AGROW>
    end
end
r.lowPulseWidths=riseEnd-fallStart;
r.lowPulseIntervals=[fallStart.' riseEnd.'];
r.stage='delimiter'; r.message='未找到宽度合法的完整delimiter';
if ~isempty(fallStart), r.failureTime=fallStart(1); end
bestRank=0; candidates=repmat(emptyCandidate(),1,0);
tol=p.numericToleranceSamples*dt;
% 标准delimiter=12.5us +/-5%；另加独立的数值测量误差，不加25%搜索容差。
for k=1:numel(riseEnd)
    width=riseEnd(k)-fallStart(k);
    if width<11.875e-6-tol || width>13.125e-6+tol, continue; end
    if numel(candidates)>=p.maxCandidates
        r.candidateLimitReached=true; break;
    end
    c=parseQuery(riseEnd,fallStart,k,dt,p);
    candidates(end+1)=c; %#ok<AGROW>
    if c.rank>bestRank
        bestRank=c.rank;
        names={'queryAccepted','crcOK','crcChecked','rxBits','fields','stage','message', ...
            'failureTime','Tari','RTcal','TRcal','pivot','delimiterWidth', ...
            'bitDurations','bitIntervals','preambleBounds','symbolTimingConsistent'};
        for n=1:numel(names), r.(names{n})=c.(names{n}); end
    end
    if c.queryAccepted, break; end
end
r.candidates=candidates;
if r.candidateLimitReached
    r.message=[r.message '；候选搜索达到上限，搜索不完整'];
end
end

function [logic,rise,fall]=compareEnvelope(t,e,mid,lower,upper)
logic=false(size(e)); state=e(1)>=mid; logic(1)=state;
rise=zeros(1,numel(e)); fall=rise; nr=0; nf=0;
for k=2:numel(e)
    if state && e(k)<lower
        nf=nf+1; fall(nf)=interpolateCross(t,e,k,lower); state=false;
    elseif ~state && e(k)>upper
        nr=nr+1; rise(nr)=interpolateCross(t,e,k,upper); state=true;
    end
    logic(k)=state;
end
rise=rise(1:nr); fall=fall(1:nf);
end

function time=interpolateCross(t,e,k,v)
fraction=(v-e(k-1))/(e(k)-e(k-1));
time=t(k-1)+max(0,min(1,fraction))*(t(k)-t(k-1));
end

function c=emptyCandidate()
c=struct('queryAccepted',false,'crcOK',false,'crcChecked',false,'rxBits',[], ...
    'fields',struct(),'stage','preamble','message','','failureTime',NaN, ...
    'Tari',NaN,'RTcal',NaN,'TRcal',NaN,'pivot',NaN,'delimiterWidth',NaN, ...
    'bitDurations',[],'bitIntervals',[],'preambleBounds',[],'rank',1,'symbolTimingConsistent',NaN);
end

function c=parseQuery(rise,fall,k,dt,p)
c=emptyCandidate(); c.delimiterWidth=rise(k)-fall(k);
c.preambleBounds=[fall(k) rise(k)]; c.failureTime=rise(k);
tol=p.numericToleranceSamples*dt;
% 本模型的前导标准一致性筛选（不是所有芯片统一的接收拒绝门限）。
% 以Tari计的发射参数1%容差和数值误差tol分别列出。
protocolFraction=.01;
if k+1>numel(rise), c.message='delimiter后缺少Data-0边沿'; return; end
c.Tari=rise(k+1)-rise(k); c.preambleBounds(end+1)=rise(k+1);
if c.Tari<6.25e-6*(1-protocolFraction)-tol || c.Tari>25e-6*(1+protocolFraction)+tol
    c.message='Data-0/Tari超出接收模型的Gen2时序范围'; c.failureTime=rise(k+1); return;
end
c.rank=2;
if k+2>numel(rise), c.message='缺少RTcal边沿'; return; end
c.RTcal=rise(k+2)-rise(k+1); c.preambleBounds(end+1)=rise(k+2);
if c.RTcal<2.5*c.Tari*(1-protocolFraction)-tol || c.RTcal>3*c.Tari*(1+protocolFraction)+tol
    c.message='RTcal不满足2.5至3倍实测Tari'; c.failureTime=rise(k+2); return;
end
c.pivot=c.RTcal/2; c.rank=3;
if k+3>numel(rise), c.message='缺少TRcal边沿'; return; end
c.TRcal=rise(k+3)-rise(k+2); c.preambleBounds(end+1)=rise(k+3);
if c.TRcal<1.1*c.RTcal*(1-protocolFraction)-tol || c.TRcal>3*c.RTcal*(1+protocolFraction)+tol
    c.message='TRcal不满足1.1至3倍实测RTcal'; c.failureTime=rise(k+3); return;
end
c.rank=4; c.stage='bits';
count=min(22,numel(rise)-(k+3));
if count>0
    boundaries=rise(k+3:k+3+count);
    c.bitDurations=diff(boundaries);
    c.bitIntervals=[boundaries(1:end-1).' boundaries(2:end).'];
    c.rxBits=double(c.bitDurations>c.pivot);
    c.rxBits(abs(c.bitDurations-c.pivot)<=p.pivotAmbiguitySamples*dt)=NaN;
end
if count<22
    c.message=sprintf('前导已识别，但只收到%d/22个码元：可能截断或边沿丢失',count);
    c.failureTime=rise(end); return;
end
c.rank=5;
amb=find(~isfinite(c.rxBits),1);
if ~isempty(amb)
    c.message=sprintf('Q%d时长位于pivot歧义区，拒绝强制判决',amb);
    c.failureTime=c.bitIntervals(amb,2); return;
end
% 6.3.1.2.8：大于4RTcal的符号无效；不要把TX的1%容差直接当Tag判决门限。
bad=find(c.bitDurations>4*c.RTcal+tol,1);
if ~isempty(bad)
    c.message=sprintf('Q%d时长超过4RTcal，协议判为无效符号',bad);
    c.failureTime=c.bitIntervals(bad,2); return;
end
% 独立的波形一致性审计：不参与pivot/CRC接受条件，不读取发射参数。
t0=c.Tari; t1=c.RTcal-c.Tari;
expected=t0+(t1-t0)*c.rxBits;
c.symbolTimingConsistent=all(abs(c.bitDurations-expected)<=protocolFraction*expected+tol);
c.rank=6; c.stage='fields'; c.fields=queryFields(c.rxBits,c.TRcal);
if c.fields.Command~=8
    c.message='命令码不是1000，非传统22位Query'; c.failureTime=c.bitIntervals(4,2); return;
end
% 表6-33：Sel=00/01均为All，其余为~SL/SL；除Command外各字段编码全部有定义。
c.rank=7; c.stage='crc'; c.crcChecked=true;
c.crcOK=isequal(queryCRC(c.rxBits(1:17)),c.rxBits(18:22));
if ~c.crcOK
    c.message='22位已恢复但CRC5失败'; c.failureTime=c.bitIntervals(end,2); return;
end
c.rank=8; c.stage='accepted'; c.queryAccepted=true; c.failureTime=NaN;
c.message='Query时序、命令字段及CRC5通过（未模拟标签盘存状态）';
end

function fields=queryFields(b,trcal)
fields.Command=bitsNumber(b(1:4)); fields.DRbit=b(5);
fields.DR=8; if b(5), fields.DR=64/3; end
fields.M=2^bitsNumber(b(6:7)); fields.TRext=b(8);
fields.Sel=bitsNumber(b(9:10)); fields.Session=bitsNumber(b(11:12));
selNames={'All','All','~SL','SL'}; fields.SelMeaning=selNames{fields.Sel+1};
fields.Target=b(13); fields.Q=bitsNumber(b(14:17));
fields.CRC5=bitsNumber(b(18:22)); fields.BLF=fields.DR/trcal;
end

function v=bitsNumber(b)
v=sum(b.*2.^(numel(b)-1:-1:0));
end

function b=queryCRC(payload)
% 与muti_BS/source/util/crc.c:149逐位反馈一致；初值09，多项式x^5+x^3+1。
c=uint8(9);
for bit=payload
    feedback=bitxor(bitget(c,5),uint8(bit));
    c=bitand(bitshift(c,1),uint8(31));
    if feedback, c=bitxor(c,uint8(9)); end
end
b=double(bitget(c,5:-1:1));
end

function printResult(r)
fprintf('\n=== Tag envelope detector + Gen2 Query: %s ===\n',r.stage);
fprintf('%s\n',r.message);
fprintf('RX bits: %s\nTX bits (scoring only): %s\n',bitsText(r.rxBits),bitsText(r.txBits));
fprintf('Accepted=%d; CRC checked=%d, pass=%d; matchesTx=%g; bit errors=%g\n', ...
    r.queryAccepted,r.crcChecked,r.crcOK,r.matchesTx,r.bitErrorCount);
fprintf('Symbol timing consistency (separate audit)=%g\n',r.symbolTimingConsistent);
fprintf('Measured Tari/RTcal/TRcal/pivot = %.4f / %.4f / %.4f / %.4f us\n', ...
    r.Tari*1e6,r.RTcal*1e6,r.TRcal*1e6,r.pivot*1e6);
end

function text=bitsText(b)
if isempty(b), text='(none)'; return; end
text=repmat('?',1,numel(b)); text(b==0)='0'; text(b==1)='1';
end

function figs=drawResults(tx,r)
p=r.parameters; t=r.t; figs=cell(1,4);
x0=t(1); x1=t(end);
if ~isempty(p.displayStart), x0=p.displayStart; end
if ~isempty(p.displayTime), x1=x0+p.displayTime; end
assert(x1>x0,'Invalid display range.');
for k=1:4
    figs{k}=figure('Color','w','Name',sprintf('Tag流程 %d',k),'Position',[40+20*k 40+15*k 1400 820]);
end
figure(figs{1});
ax=subplot(2,1,1); plot(t*1e6,abs(tx.iq1),'b'); hold on;
plot(t*1e6,abs(tx.iq2),'--','Color',[.7 .3 .1]); styleAxes(ax);
legend('Reader 1 PIE包络','Reader 2 PIE包络'); ylabel('幅度'); xlabel('时间 (us)');
scale=max([abs(tx.iq1(:));abs(tx.iq2(:));1e-3]); ylim([0 2.6*scale]); xlim([x0 x1]*1e6);
title('1. 发送比特 -> PIE包络 -> 乘射频载波（标签为发送端说明，不供接收判决）');
if all(isfield(tx,{'symbolStart','symbolEnd','symbolNames','symbolDurations'}))
    for k=1:numel(tx.symbolStart)
        plot([tx.symbolStart(k) tx.symbolStart(k)]*1e6,[0 scale],':k');
        text(mean([tx.symbolStart(k) tx.symbolEnd(k)])*1e6,1.1*scale, ...
            sprintf('%s %.2fus',tx.symbolNames{k},tx.symbolDurations(k)*1e6), ...
            'Rotation',90,'FontSize',8,'Interpreter','none');
    end
end
ax=subplot(2,1,2); hold on; styleAxes(ax);
if all(isfield(tx,{'rf1','rf2','parameters'}))
    w=p.rfWindow; if isempty(w), w=200e-9; end
    fsRF=20*max(tx.parameters.fc1,tx.parameters.fc2);
    N=ceil(w*fsRF); assert(N<=1e6,'Shorten rfWindow.');
    center=tx.parameters.delimiter+tx.parameters.Tari-tx.parameters.PW;
    tt=center-w/2+(0:N)/fsRF;
    s1=tx.rf1(tt); s2=tx.rf2(tt);
    if p.readerCount==1, s2=zeros(size(s2)); end
    plot((tt-tt(1))*1e9,s1); plot((tt-tt(1))*1e9,s2); plot((tt-tt(1))*1e9,s1+s2,'k');
    legend('真实RF 1','真实RF 2','真实RF合成'); xlim([0 w*1e9]);
    title(sprintf('发送端无噪声真实RF局部：f1=%.6f MHz，f2=%.6f MHz；从%.3fus开始', ...
        tx.parameters.fc1/1e6,tx.parameters.fc2/1e6,tt(1)*1e6));
else
    text(.05,.5,'传入记录无RF函数，无法生成真实RF局部；不伪造GHz采样', ...
        'Units','normalized','FontName','Microsoft YaHei');
end
xlabel('局部时间 (ns)'); ylabel('RF幅度');

figure(figs{2}); ax=subplot(2,1,1); hold on; styleAxes(ax);
reference=p.referenceFreq;
if isfield(tx,'parameters') && isfield(tx.parameters,'fLO'), reference=tx.parameters.fLO; end
assert(abs(reference-p.viewLO)<r.Fs/2,'viewLO outside display sampled bandwidth.');
z=r.receivedIQ;
displayIQ=z.*exp(1i*2*pi*(reference-p.viewLO)*t);
plot(t*1e6,real(displayIQ),'Color',[.2 .32 .66]);
plot(t*1e6,abs(z),'--r'); plot(t*1e6,-abs(z),'--r');
xlim([x0 x1]*1e6); ylabel('幅度'); xlabel('时间 (us)');
title(sprintf('2. 接收调制波形：IF显示参考=%.6f MHz（非真实RF周期，非Tag本振）',p.viewLO/1e6));
legend('合成IF振荡','正/负包络');
ax=subplot(2,1,2); plot(t*1e6,r.rawEnvelope,'Color',[.65 .65 .65]); hold on;
plot(t*1e6,r.filteredEnvelope,'b','LineWidth',1.2); styleAxes(ax); xlim([x0 x1]*1e6);
plot(t*1e6,r.cleanEnvelope,':','Color',[.8 .3 .1]);
legend('实际接收检波值','因果低通后','无噪声参考'); xlabel('时间 (us)'); ylabel('包络');
title(sprintf('Tag检波：LPF %.1fkHz；噪声=%d，SNR=%.1fdB；离线阈值可能受噪声极值影响',p.lpfCutoff/1e3,p.noiseEnabled,p.SNR_dB));

figure(figs{3}); ax=subplot(2,1,1); plot(t*1e6,r.filteredEnvelope); hold on; styleAxes(ax);
if isfinite(r.threshold)
    plot([t(1) t(end)]*1e6,[r.thresholdLow r.thresholdLow],'--r');
    plot([t(1) t(end)]*1e6,[r.thresholdHigh r.thresholdHigh],'--m');
    plot(r.riseTimes*1e6,repmat(r.thresholdHigh,size(r.riseTimes)),'g^');
    plot(r.fallTimes*1e6,repmat(r.thresholdLow,size(r.fallTimes)),'rv');
end
for k=1:numel(r.preambleBounds)
    xx=r.preambleBounds(k)*1e6; yl=ylim; plot([xx xx],yl,':k');
end
if isfinite(r.failureTime), yl=ylim; plot([r.failureTime r.failureTime]*1e6,yl,'--k'); end
xlim([x0 x1]*1e6); xlabel('时间 (us)'); ylabel('检波包络');
title(['3. 检测前导/边沿：' r.message],'Interpreter','none');
ax=subplot(2,2,3); stairs(t*1e6,double(r.logic)); styleAxes(ax); ylim([-.1 1.2]); xlim([x0 x1]*1e6);
title('比较器高低电平不是PIE逻辑bit'); xlabel('时间 (us)');
ax=subplot(2,2,4); hold on; styleAxes(ax);
if ~isempty(r.bitDurations)
    stem(1:numel(r.bitDurations),r.bitDurations*1e6,'filled');
else
    text(.1,.5,'尚无有效码元时长','Units','normalized','FontName','Microsoft YaHei');
end
if isfinite(r.pivot), plot([.5 22.5],[r.pivot r.pivot]*1e6,'--r'); end
xlim([.5 22.5]); xlabel('bit index'); ylabel('时长 (us)');
title(sprintf('实测Tari/RTcal/TRcal=%.2f/%.2f/%.2fus; pivot=%.2fus', ...
    r.Tari*1e6,r.RTcal*1e6,r.TRcal*1e6,r.pivot*1e6));

figure(figs{4});
rx=NaN(1,22); rx(1:min(22,numel(r.rxBits)))=r.rxBits(1:min(22,numel(r.rxBits)));
for row=1:2
    ax=subplot(3,1,row); hold on; styleAxes(ax);
    b=rx; label='RX bits（接收恢复）';
    if row==1, b=NaN(1,22); if numel(r.txBits)==22, b=r.txBits; end; label='TX bits（只供事后评分）'; end
    stairs(.5:1:22.5,[b b(end)],'LineWidth',1.3);
    for k=1:22
        txt='-'; color=[.1 .1 .1];
        if isfinite(b(k)), txt=sprintf('%d',b(k));
        elseif row==2 && k<=numel(r.rxBits), txt='?'; end
        if row==2 && numel(r.txBits)==22 && isfinite(b(k)) && b(k)~=r.txBits(k)
            color=[.8 0 0]; plot(k,b(k),'ro','MarkerSize',8);
        end
        text(k,1.18,txt,'HorizontalAlignment','center','Color',color);
    end
    ylim([-.15 1.5]); xlim([.5 22.5]); set(ax,'XTick',1:22); title(label); ylabel('bit');
end
subplot(3,1,3); axis off;
summary=sprintf(['4. %s\nQuery接受=%d；CRC已检查=%d；CRC通过=%d；TX/RX完全一致=%g\n' ...
    '完整bit error=%g（NaN=未完整解码）；可比位置错误=%g；缺失=%d；歧义=%d\n' ...
    '本结果仅针对当前检波模型；红圈为错误位，-为缺失，?为歧义。'], ...
    r.message,r.queryAccepted,r.crcChecked,r.crcOK,r.matchesTx,r.bitErrorCount, ...
    r.comparableBitErrors,r.missingBitCount,r.ambiguousBitCount);
text(0,1,summary,'Units','normalized','VerticalAlignment','top','Interpreter','none', ...
    'FontName','Microsoft YaHei','FontSize',11);
end

function styleAxes(ax)
set(ax,'FontName','Microsoft YaHei','FontSize',10); grid on; box on;
end

function report=runTests()
% 内置可重复验证；发射fixture与接收器隔离，真值只供评分。
payload='10001101000000100'-'0'; bits=[payload queryCRC(payload)];
assert(isequal(bits,'1000110100000010001010'-'0'),'CRC known vector failed.');
names={'single','aligned','delay16','delayMinus16','freq1000','phase90','unequal','cancel', ...
    'badCRC','truncated','CW','badDelimiter','noFilter','hysteresis','higherFs'};
records=cell(size(names));
for k=1:numel(names)
    delay=0; df=0; phase=0; amplitude=1; fs=100e6; b=bits; delimiter=12.5e-6;
    opts=struct('verbose',false);
    switch names{k}
        case 'single', amplitude=0;
        case 'delay16', delay=16e-6;
        case 'delayMinus16', delay=-16e-6;
        case 'freq1000', df=1000;
        case 'phase90', phase=pi/2;
        case 'unequal', amplitude=.3;
        case 'cancel', phase=pi;
        case 'badCRC', b(end)=1-b(end);
        case 'badDelimiter', delimiter=20e-6;
        case 'noFilter', opts.filterEnabled=false;
        case 'hysteresis', opts.hysteresisFraction=.04;
        case 'higherFs', fs=200e6;
    end
    tx=fixture(b,fs,delay,df,phase,amplitude,delimiter);
    if strcmp(names{k},'truncated')
        keep=tx.t<400e-6; tx.t=tx.t(keep); tx.iq1=tx.iq1(keep); tx.iq2=tx.iq2(keep);
    elseif strcmp(names{k},'CW')
        tx.iq1=ones(size(tx.t)); tx.iq2=tx.iq1;
    end
    r=simulate_gen2_tag_query(tx,false,opts);
    if any(strcmp(names{k},{'single','aligned','phase90','unequal','noFilter','higherFs'}))
        assert(r.queryAccepted && r.crcOK && r.matchesTx==1,['Baseline failed: ' names{k}]);
    elseif any(strcmp(names{k},{'cancel','badCRC','truncated','CW','badDelimiter'}))
        assert(~r.queryAccepted,['Invalid signal accepted: ' names{k}]);
    end
    if strcmp(names{k},'badCRC'), assert(r.crcChecked && ~r.crcOK); end
    if strcmp(names{k},'cancel'), assert(strcmp(r.stage,'signal') && isnan(r.matchesTx)); end
    % 修改发送真值只能改变评分；不能改变判决比特和接收结果。
    if strcmp(names{k},'aligned')
        tx.queryBits=1-tx.queryBits;
        r2=simulate_gen2_tag_query(tx,false,opts);
        assert(isequal(r.rxBits,r2.rxBits) && r2.queryAccepted && r2.matchesTx==0);
        opts.displayTime=10e-6;
        r3=simulate_gen2_tag_query(tx,false,opts);
        assert(isequal(r.rxBits,r3.rxBits) && r3.queryAccepted);
    end
    records{k}=struct('name',names{k},'accepted',r.queryAccepted,'stage',r.stage,'crcOK',r.crcOK, ...
        'matchesTx',r.matchesTx,'Tari',r.Tari);
    fprintf('TEST %-16s accepted=%d stage=%s CRC=%d\n',names{k},r.queryAccepted,r.stage,r.crcOK);
end
assert(abs(records{2}.Tari-records{15}.Tari)<2/100e6,'Sampling convergence check failed.');
report=[records{:}];
% 检查新手动生成器及小样本扫描；不执行完整7924点。
manual=simulate_gen2_tag_query([],false,struct('readerCount',1,'verbose',false));
assert(manual.queryAccepted && manual.matchesTx==1 && manual.bitErrorCount==0);
base=manual.parameters; base.readerCount=2;
fields={'delay2','phaseDifferenceDeg','frequencyDifference','amplitudeRatio','fc1','fc2'};
samples={[-25e-6 0 25e-6],[-180 0 180],[-1e4 0 1e4],[0 1 2], ...
    base.fc1+[-10 0 10],base.fc2+[-10 0 10]};
for j=1:numel(fields)
    s=runSweep(base,fields{j},samples{j},false);
    for n=1:3
        cfg=scanParameter(base,fields{j},samples{j}(n));
        q=simulate_gen2_tag_query([],false,cfg);
        assert(q.queryAccepted==s.queryAccepted(n) && q.crcOK==s.crcOK(n));
        assert(isequaln(q.bitErrorCount,s.bitErrorCount(n)));
        assert(isequaln(q.rxBits,s.rxBits(n,1:numel(q.rxBits))));
    end
end
assert(numel((-2500:2500)*10e-9)==5001 && numel((-360:360)*.5)==721);
assert(numel((-1000:1000)*10)==2001 && numel((0:200)*.01)==201);
fprintf('Manual generation and 18-point scan/manual agreement assertions passed.\n');
end

function report=runGridTests()
% 小网格验收；不启用用户注释中的大扫描。运行：simulate_gen2_tag_query('testgrid')
clockStart=tic;
single=simulate_gen2_tag_query([],false,struct('readerCount',1,'verbose',false));
assert(single.queryAccepted && single.crcOK && single.matchesTx==1 && single.bitErrorCount==0);
base=single.parameters; base.readerCount=2; base.Fs=20e6; base.delay2=0;
a=struct('parameter','delay2','start',-25e-6,'stop',25e-6,'step',100e-9);
v=axisValues(a,base.maxScanTrials);
assert(numel(v)==501 && abs(v(251))<1e-18 && abs(v(end)-25e-6)<1e-18);
assert(max(abs(diff(v)-100e-9))<1e-18);
a.stop=25.05e-6; assert(numel(axisValues(a,base.maxScanTrials))==501);
spec.x=struct('parameter','delay2','values',[0 3e-6]);
spec.y=struct('parameter','phaseDifferenceDeg','values',[0 90]);
spec.slice=struct('parameter','frequencyDifference','values',[0 1000]); spec.makePlots=false;
s=runGrid(base,spec); assert(isequal(s.dims,[2 2 2]) && s.repeats==1);
% 阶段显示编号、并列众数、无效配置及第三维切片的独立测试。
fake=s; fake.stageCounts(:)=0; fake.valid(:)=true; fake.validTrials(:)=1;
order={'accepted','signal','delimiter','preamble','bits','fields','crc','other'};
for j=1:8
    fake.stageCounts(j,strcmp(fake.stageNames,order{j}))=1;
end
[map,share,tie]=stageSummary(fake);
assert(isequal(map(:),(0:7).') && all(share(:)==1) && ~any(tie(:)));
fake.stageCounts(1,strcmp(fake.stageNames,'signal'))=1; fake.validTrials(1)=2;
fake.valid(8)=false; fake.validTrials(8)=0;
[map,share,tie]=stageSummary(fake);
assert(map(1)==0 && share(1)==.5 && tie(1) && isnan(map(8)));
for g=1:8
    [iy,ix,is]=ind2sub(s.dims,g); r=replayTrial(s,[ix iy is 1],false);
    b=repmat(int8(-1),1,22); q=r.rxBits; q(~isfinite(q))=-2; b(1:numel(q))=int8(q);
    assert(isequal(b,s.rxBits(g,:)) && s.crcOK(g)==r.crcOK);
end
q=applyAxes(base,{'frequencyDifference','fc1'},[100 920e6]); assert(q.fc2==920e6+100);
expectFailure(@() applyAxes(base,{'fc2','frequencyDifference'},[922e6 10]));
expectFailure(@() applyAxes(base,{'SNR_dB'},30));
bad=base; bad.maxScanTrials=2; expectFailure(@() runGrid(bad,spec));
invalid=spec; invalid=rmfield(invalid,'slice');
invalid.x=struct('parameter','PW','values',[1e-6 12.5e-6]);
sBad=runGrid(base,invalid); assert(sum(~sBad.valid)==2 && all(sBad.validTrials(~sBad.valid)==0));
invalid.x.values=1e-6; expectFailure(@() runGrid(base,invalid));
noisy=base; noisy.noiseEnabled=true; noisy.scanRepeats=2;
tiny=spec; tiny.x.values=0; tiny.y.values=180; tiny.slice.values=0;
state=rng; sn=runGrid(noisy,tiny); assert(isequal(state,rng));
rn=replayTrial(sn,[1 1 1 1],false); rn2=replayTrial(sn,[1 1 1 1],false);
assert(rn.noisePower>0 && max(rn.cleanEnvelope)<1e-10);
assert(isequal(rn.receivedIQ,rn2.receivedIQ) && numel(unique(sn.seed))==2);
different=replayTrial(sn,[1 1 1 2],false); assert(~isequal(rn.receivedIQ,different.receivedIQ));
incomplete=sn.missing>0 | sn.ambiguous>0;
assert(all(isnan(sn.bitErrors(incomplete))) && ~any(sn.correct(incomplete)));
noiseOff=base; noiseOff.noiseSeed=77;
r1=simulate_gen2_tag_query([],false,base); r2=simulate_gen2_tag_query([],false,noiseOff);
assert(isequaln(r1.rxBits,r2.rxBits) && isequal(r1.receivedIQ,r2.receivedIQ));
% 无噪声边界观察：先粗查0~10us的成败变化，再比较变化区间中点100/200MHz。
coarse=zeros(1,11);
for j=0:10
    cfg=base; cfg.delay2=j*1e-6; cfg.Fs=100e6;
    rr=simulate_gen2_tag_query([],false,cfg); coarse(j+1)=rr.queryAccepted && rr.matchesTx==1;
end
edges=find(diff(coarse)~=0); convergence=zeros(numel(edges),3);
for j=1:numel(edges)
    cfg=base; cfg.delay2=(edges(j)-.5)*1e-6;
    cfg.Fs=100e6; ra=simulate_gen2_tag_query([],false,cfg);
    cfg.Fs=200e6; rb=simulate_gen2_tag_query([],false,cfg);
    convergence(j,:)=[cfg.delay2 ra.queryAccepted rb.queryAccepted];
end
report=struct('passed',true,'elapsedSeconds',toc(clockStart),'boundaryObservations',convergence);
fprintf('GRID TESTS passed in %.2fs. Boundary observations are not hardware tolerances.\n',toc(clockStart));
disp(convergence);
end

function expectFailure(action)
failed=false;
try
    action();
catch
    failed=true;
end
assert(failed,'Expected invalid configuration to be rejected.');
end

function tx=fixture(bits,Fs,delay,df,phase,amplitude,delimiter)
Tari=25e-6; PW=12.5e-6; rt=70e-6; tr=133333e-9;
Ts=[Tari rt tr Tari+bits*(rt-2*Tari)];
durations=delimiter; levels=.1;
for T=Ts, durations=[durations T-PW PW]; levels=[levels 1 .1]; end %#ok<AGROW>
events=[0 cumsum(durations)]; levels=[levels 1];
t=min(0,delay)-400e-6+(0:ceil((events(end)+abs(delay)+500e-6)*Fs))/Fs;
span=.3*Tari/(2*sin(asin(.8)/3));
a=fixtureEnvelope(t,events,levels,span); b=fixtureEnvelope(t-delay,events,levels,span);
tx=struct('t',t,'iq1',a,'iq2',amplitude*b.*exp(1i*(2*pi*df*t+phase)),'queryBits',bits);
tx.parameters=struct('fLO',922.125e6,'fc1',922.125e6,'fc2',922.125e6+df, ...
    'delay2',delay,'modDepth',.9);
end

function a=fixtureEnvelope(t,events,levels,span)
a=ones(size(t)); previous=1;
for k=1:numel(events)
    u=max(0,min(1,(t-events(k))/span+.5));
    a=a+(levels(k)-previous)*u.^2.*(3-2*u); previous=levels(k);
end
end
