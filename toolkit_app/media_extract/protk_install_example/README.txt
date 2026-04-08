Current settings in this project are to build application in dll mode.

1. Open Microsoft Visual Studio, Click File>Open>Project/Solution. The Open Project dialog opens. 
   Browse the protk_install_example directory and select make_install.sln


2. Click Build>Build make_install. The application should build without errors. This creates the Creo 
   Parametric Toolkit DLL/EXE file called pt_inst_test.dll/pt_inst_test.exe. If the application fails, 
   check that in make file make_install PROTOOL_SRC points at proper location (Pro/E installation 
   directory containing toolkit directory init).

3. Modify exec_file path and text_dir path in protk_install_example/make_install/creotk.dat file as:
   exec_file  <full directory path>\ pt_inst_test.dll
   text_dir   <full directory path>\text
   
   Start Pro/E and register this updated creotk.dat file by clicking 
   Tools->Auxiliary Applications->Register Auxiliary application-> <full directory path>\creotk.dat

4. Click Tools->File->Install Test. The Creo Parametric Toolkit Install Test Results message window opens, 
   indicating that the installation test has succeeded

5. To build application in exe mode, updated the project setting as:
   At Project->Properties->Configuration Properties->NMake
   Update "Build Command Line" and "Rebuild Command Line" to "nmake /f make_install" 
   Update Output to pt_inst_test.exe
   In protk_install_example/make_install directory, copy creotk.dat_exe to creotk.dat.
   Follow steps 3-5 above to build and run this application in exe mode.
