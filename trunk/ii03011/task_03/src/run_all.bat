@echo off
chcp 65001 > nul
setlocal
rem Скрипт лежит в src, рабочим каталогом делаем корень проекта
cd /d "%~dp0.."
if exist "C:\msys64\ucrt64\bin\g++.exe" set "PATH=C:\msys64\ucrt64\bin;%PATH%"



set PY=python
if exist ".venv\Scripts\python.exe" set PY=.venv\Scripts\python.exe

echo =======================================
echo  [STEP 0/4] Checking tools...
echo =======================================
for %%T in (g++ cmake mingw32-make doxygen python) do (
  where %%T >nul 2>nul
  if errorlevel 1 (
    echo [ERROR] %%T not found in PATH
    goto :fail
  )
  echo found: %%T
)

echo =======================================
echo  [STEP 1/4] Compiling and Testing...
echo =======================================
if exist build rmdir /s /q build
mkdir build
pushd build
cmake ..\src -G "MinGW Makefiles" -DCMAKE_BUILD_TYPE=Debug
if errorlevel 1 ( echo [ERROR] CMake failed! & popd & goto :fail )
cmake --build .
if errorlevel 1 ( echo [ERROR] Build failed! & popd & goto :fail )
echo ---------- ctest ----------
ctest --output-on-failure
if errorlevel 1 ( echo [ERROR] Tests failed! & popd & goto :fail )
popd

echo =======================================
echo  [STEP 2/4] Generating Doxygen Docs...
echo =======================================
if not exist src\Doxyfile (
  echo [ERROR] src\Doxyfile not found!
  goto :fail
)
pushd src
doxygen Doxyfile
set DOXY_ERR=%errorlevel%
popd
if not "%DOXY_ERR%"=="0" ( echo [ERROR] Doxygen generation failed! & goto :fail )


echo =======================================
echo  [STEP 3/4] Simulation (interactive)
echo =======================================
if not exist results mkdir results
if not exist doc\img mkdir doc\img

:run
echo.
build\ii03011_task_03_app.exe results\last.csv
if errorlevel 1 goto :fail

echo.
echo Opening graph window...
%PY% src\visual.py results\last.csv
if errorlevel 1 goto :fail

echo.
set AGAIN=
set /p AGAIN=Run another simulation? (y/n): 
if /i "%AGAIN%"=="y" goto :run

echo =======================================
echo  [STEP 4/4] Execution Finished Successfully!
echo =======================================
pause
exit /b 0

:fail
echo.
echo =======================================
echo  FAILED. See the error message above.
echo =======================================
pause
exit /b 1
