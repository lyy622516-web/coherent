echo off
::获取日期 将格式设置为：20110820
set datevar=%date:~0,4%%date:~5,2%%date:~8,2%
::获取时间中的小时 将格式设置为：24小时制
set timevar=%time:~0,2%
if /i %timevar% LSS 10 (
set timevar=0%time:~1,1%
)
::获取时间中的分、秒 将格式设置为：3220 ，表示 32分20秒
set timevar=%timevar%%time:~3,2%%time:~6,2%
echo on

copy Objects\FM8418GFM.hex Objects\FM8418GFM_%datevar%%timevar%.hex
copy Objects\FM8418GFM.hex ..\tool\上位机\FM8418_RfidTool\FM8418GFM_%datevar%%timevar%.hex
copy ..\tool\iap\Objects\FM8418GFM_iap_app.hex ..\tool\Jflash_SWD_烧录\FM8418GFM_iap_app_%datevar%%timevar%.hex
copy ..\tool\iap\Objects\FM8418GFM_iap_app.hex ..\tool\烧录脚本\Jlink_FM15F3xx_download\FM8418GFM_iap_app.hex
copy ..\tool\iap\Objects\FM8418GFM_iap_app.hex ..\tool\烧录脚本\Jlink_FM15F3xx_disableboot_download\FM8418GFM_iap_app.hex
copy Objects\FM8418GFM.hex ..\tool\Jflash_SWD_烧录\FM8418GFM_%datevar%%timevar%.hex
C:\Keil_v5\\ARM\ARMCC\bin\fromelf.exe --bin --output=FM8418GFM.bin .\Objects\FM8418GFM.axf
del /q/a/f/s appmain.o


