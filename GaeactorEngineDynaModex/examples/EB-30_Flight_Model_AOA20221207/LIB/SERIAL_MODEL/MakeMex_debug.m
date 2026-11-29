disp('Make serial send mex');
mex -g 'SerialSend_SFUN.cpp' 'SerialManager.cpp' 'pcomm.lib'
disp('Make serial recv mex');
mex -g 'SerialRecv_SFUN.cpp' 'SerialManager.cpp' 'pcomm.lib'
