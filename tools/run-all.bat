@echo off
REM Usage: tools\run-all.bat  (build runner.exe first)
set FAILED=0
for %%f in (scenarios\*.csv) do (
    runner.exe %%f
    if errorlevel 1 set FAILED=1
)
if %FAILED%==1 (
    echo SOME TESTS FAILED
    exit /b 1
)
echo ALL TESTS PASSED
exit /b 0