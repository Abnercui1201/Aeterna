@echo off
set QT_BIN=C:\Qt\Qt5.14.0\5.14.0\mingw73_64\bin
set QT_PLUGINS=C:\Qt\Qt5.14.0\5.14.0\mingw73_64\plugins
set TARGET_DIR=C:\Project\A02_QTProject\Aeterna\260510\build-Aeterna-Desktop_Qt_5_14_0_MinGW_64_bit-Release\Release
set SDK_DLL=C:\Project\A02_QTProject\Aeterna\260510\Aeterna\dll64\LTDMC.dll

echo [1/4] Preparing target directory...
if not exist "%TARGET_DIR%\platforms" mkdir "%TARGET_DIR%\platforms"

echo [2/4] Running windeployqt...
set PATH=%QT_BIN%;%PATH%
set QT_PLUGIN_PATH=%QT_PLUGINS%
"%QT_BIN%\windeployqt.exe" --no-translations --no-compiler-runtime "%TARGET_DIR%\Aeterna.exe"

echo [3/4] Copying SDK dependencies...
copy /y "%SDK_DLL%" "%TARGET_DIR%\" 2>nul
if exist "config.json" (
    copy /y "config.json" "%TARGET_DIR%\"
)

echo [4/5] Copying custom plugins...
if not exist "%TARGET_DIR%\plugins" mkdir "%TARGET_DIR%\plugins"
copy /y "output\plugins\*.dll" "%TARGET_DIR%\plugins\" 2>nul

echo [5/5] Copying MinGW runtime...
copy /y "%QT_BIN%\libgcc_s_seh-1.dll" "%TARGET_DIR%\"
copy /y "%QT_BIN%\libstdc++-6.dll" "%TARGET_DIR%\"
copy /y "%QT_BIN%\libwinpthread-1.dll" "%TARGET_DIR%\"

echo ==============================================
echo Deployment completed! 
echo Target: %TARGET_DIR%
echo ==============================================
pause
