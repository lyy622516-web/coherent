# RFIDReader

## need to do
1. build commands data
2. save config to files
3. read config from files

Comments the Saving / Reading config from the config files.

add a button -> hide / show some buttons

信道信息 ; EPC的低8位 异或 CRC 的低8位.
6C -> 假数据. 显示 EPC 

## Version

### 1.2.13

1. Fix 组网功能返回数据检查

### 1.2.12

1. 增加 组网功能

### 1.2.11

1. 6C -> 扫描到即显示

### 1.2.9

1. Fix OP_INVENTORY_RET_6C 真实数据处理的bug

### 1.2.8

1. 初始化增加 本真功率, 自干扰对消使能.
2. 显示实验室功能
3. 更新 Config_F / Config_S 的Tag 数据
4. 执行 Config_F / Config_S 后更新 ListCtrl
4. 6C 界面 假数据.

### 1.2.7

Simulate EPC data.

### 1.2.6

Run Command:
1. Inventory and Stop Inventory
2. Config_F
3. Config_S

### 1.2.5

support com17.

### 1.2.2 - 1.2.4

1. Change UI

### 1.2.1

1. Add the new borad X_FDM.
   1. In order to implementing this feature ASAP, copy "Dlg6c.h" and "Dlg6c.cpp".
   2. Finished the part of UI

2. add the version info to the dialog caption. Modify it in "ReaderV1\Domestic_Board_6cDlg.cpp"

### 1.1.1

The Init version.