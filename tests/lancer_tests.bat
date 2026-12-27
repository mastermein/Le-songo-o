@echo off
rem Lance TOUS les tests : construit avec Jenga, puis lance chaque programme de test.
rem A lancer depuis la racine du depot :  tests\lancer_tests.bat
jenga build --config Release
if errorlevel 1 (
  echo LA CONSTRUCTION A ECHOUE
  exit /b 1
)
set ECHECS=0
for %%P in (TestRegles TestScenario TestParties TestSauvegarde) do (
  echo ===== %%P =====
  Build\Bin\Release-Windows\%%P\%%P.exe
  if errorlevel 1 set ECHECS=1
)
if "%ECHECS%"=="0" (
  echo TOUS LES TESTS PASSENT
) else (
  echo IL Y A DES ECHECS
  exit /b 1
)
