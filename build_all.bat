@echo off
rem FlowerBox: desktop build, tests, APK. Log: D:\FlowerBoxAPK\build.log
setlocal
set "LOG=D:\FlowerBoxAPK\build.log"
rem a Gradle daemon left from an earlier run can keep files open - stop it first
set "JAVA_HOME=D:\Java\jdk-17"
if exist Q:\build-apk\android-build\gradlew.bat call Q:\build-apk\android-build\gradlew.bat --stop -p Q:\build-apk\android-build >nul 2>&1
if not exist D:\FlowerBoxAPK mkdir D:\FlowerBoxAPK
echo started %date% %time% > "%LOG%"
set "ROOT=%~dp0"
if not exist Q:\CMakeLists.txt subst Q: "%ROOT:~0,-1%"
if not exist Q:\CMakeLists.txt echo NO Q: DRIVE >> "%LOG%"
if not exist Q:\CMakeLists.txt goto end
set "PATH=D:\qt\Tools\mingw1310_64\bin;D:\qt\6.11.2\mingw_64\bin;D:\qt\Tools\Ninja;D:\qt\Tools\CMake_64\bin;D:\Java\jdk-17\bin;%PATH%"
set "JAVA_HOME=D:\Java\jdk-17"
set "ANDROID_SDK_ROOT=D:\Android\Sdk"
rem without the Gradle daemon: it keeps the log open and the script never reaches signing
set "GRADLE_OPTS=-Dorg.gradle.daemon=false"

echo [1/4] desktop build...
echo === build desktop === >> "%LOG%"
cmake -S Q:/ -B Q:/build >> "%LOG%" 2>&1
cmake --build Q:/build >> "%LOG%" 2>&1
if errorlevel 1 echo BUILD FAILED >> "%LOG%"
if errorlevel 1 goto end

echo [2/4] tests...
cd /d Q:\build
echo === tst_packaging === >> "%LOG%"
tst_packaging.exe >> "%LOG%" 2>&1
echo === tst_shop === >> "%LOG%"
tst_shop.exe >> "%LOG%" 2>&1
echo === tst_network === >> "%LOG%"
tst_network.exe >> "%LOG%" 2>&1

echo [3/4] APK...
echo === apk === >> "%LOG%"
cmake -S Q:/ -B Q:/build-apk >> "%LOG%" 2>&1
cmake --build Q:/build-apk --target apk >> "%LOG%" 2>&1

echo [4/4] sign...
echo === sign === >> "%LOG%"
set "BT=D:\Android\Sdk\build-tools\36.0.0"
if exist D:\FlowerBoxAPK\aligned.apk del D:\FlowerBoxAPK\aligned.apk
"%BT%\zipalign.exe" -f -p 4 Q:\build-apk\android-build\build\outputs\apk\release\android-build-release-unsigned.apk D:\FlowerBoxAPK\aligned.apk >> "%LOG%" 2>&1
call "%BT%\apksigner.bat" sign --ks D:\Android\flowerbox-debug.keystore --ks-pass pass:android --ks-key-alias flowerbox --out D:\FlowerBoxAPK\FlowerBox.apk D:\FlowerBoxAPK\aligned.apk >> "%LOG%" 2>&1
call "%BT%\apksigner.bat" verify D:\FlowerBoxAPK\FlowerBox.apk >> "%LOG%" 2>&1
if errorlevel 1 echo APK VERIFY FAILED >> "%LOG%"
if not errorlevel 1 echo APK OK >> "%LOG%"
if exist D:\FlowerBoxAPK\aligned.apk del D:\FlowerBoxAPK\aligned.apk

:end
echo finished %date% %time% >> "%LOG%"
echo Done. Log: D:\FlowerBoxAPK\build.log
pause
