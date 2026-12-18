copy /y iap.hex FM8418GFM_iap_app.hex

@echo off
set "file_name=FM8418GFM_iap_app.hex"
set "file_name_app=FM8418GFM.hex"
set pro_line=
set back_line=1

set replace_line=1
set replace_content=:04F0000055AA00000D

for /f %%a in ('type "%file_name%"^|find /c /v ""') do (echo %%a&set num_line=%%a)
set/a last_line=num_line-back_line
set/a replace_line=num_line-replace_line

@echo %replace_line%
cd.>"%temp%\tmp.txt"
for /f "tokens=1* delims=:" %%a in ('findstr/n .* "%file_name%"') do (
if %%a leq %last_line% (if %%a equ %replace_line% (echo.%replace_content%
echo.:%%b) else (echo.:%%b)) else (goto:end)
)>>"%temp%\tmp.txt"
:end ==============================================================
for /f "tokens=1* delims=:" %%a in ('findstr/n .* "%file_name_app%"') do (
echo.:%%b
)>>"%temp%\tmp.txt"
:end ==============================================================
type "%temp%\tmp.txt">%file_name%

