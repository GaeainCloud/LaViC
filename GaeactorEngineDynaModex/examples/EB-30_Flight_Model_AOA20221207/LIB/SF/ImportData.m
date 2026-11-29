function [ data ] = ImportData( data_file )
%IMPORTAERODATA Summary of this function goes here
%  本函数将数据文件导入Matlab工作空间
% 数据文件编制标准参考《数据文件格式标准说明_v1.1b.docx》
% ============= Inputs Variables =======================
% 1. data_file: string变量, 数据库文件名，或文件路径，
% ============= Outputs Variables =======================
% 1. data: 数据结构体变量，包含数据文件中的所有数据信息
% ==================Modify info=========================
% Last modified by:            XueSongbai
% Last modified time:         2017/06/17
%----------------------Function Start--------------------------------------
%% 打开文件data_file
fid = fopen(data_file, 'r');
if(fid < 0)
    error('无效的文件路径!');
end
iLine = 0;%当前行数
%
% 寻找文件开始符
Flag_SOF = 0;
while(Flag_SOF == 0)
    tLine = fgetl(fid);
    iLine = iLine + 1;
    if( ~ischar(tLine))
        fclose(fid);
        error(['指针已到文件末尾，未发现文件开始符*SOF，当前行数 = ' num2str(iLine)]);
    end
    tLine = strtrim(tLine);
    if(isempty(tLine))% 空行跳过
        continue;
    end
    if(tLine(1) == '*')
        tLine = strtrim(tLine(2:end));
        if(strcmp(tLine, 'SOF'))
            Flag_SOF = 1;
        end
    end
end
%
%% 读取数据
% init data struct
data.ListOfScale = {};
iScale = 0;
data.ListOfVector = {};
iVector = 0;
data.ListOfMatrix = {};
iMatrix = 0;
data.ListOfEquation = {};
iEquation = 0;
%
Flag_EOF = 0;
while(Flag_EOF == 0)
    tLine = fgetl(fid);
    iLine = iLine + 1;
    if( ~ischar(tLine))
        fclose(fid);
        error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
    end
    tLine = strtrim(tLine);
    if(isempty(tLine))% 空行跳过
        continue;
    end
    switch tLine(1)
        case '%'   % 文本注释行符号
            continue;
            %%%%%%%%%%%%%%%%%%%  end of case '%'   %%%%%%%%%%%%%%%%
        case '$'    % 标量符号
            % 读取标量名
            varname = strtrim(tLine(2:end));
            try
                eval(['data.' varname '= [];']);
                iScale = iScale + 1;
                data.ListOfScale{iScale} = varname;
            catch
                fclose(fid);
                error(['无效的变量名，当前行数 = ' num2str(iLine)]);
            end
            %
            % 读取标量值
            Flag_CaseDone = 0;
            while(Flag_CaseDone == 0)
                tLine = fgetl(fid);
                iLine = iLine + 1;
                if( ~ischar(tLine))
                    fclose(fid);
                    error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
                end
                tLine = strtrim(tLine);
                if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
                    continue;
                end
                var = str2double(tLine);
                if( isscalar(var) && isfinite(var))
                    eval(['data.' varname '= var;']);
                    Flag_CaseDone = 1;
                else
                    fclose(fid);
                    error(['无效的变量值，应为一个标量，当前行数 = ' num2str(iLine)]);
                end
            end
            %
            %%%%%%%%%%%%%%%%%%  end of case '$'   %%%%%%%%%%%%%%%%
        case '!'    % 向量符号
            % 读取向量名
            varname = strtrim(tLine(2:end));
            try
                eval(['data.' varname '= [];']);
                iVector = iVector + 1;
                data.ListOfVector{iVector} = varname;
            catch
                fclose(fid);
                error(['无效的变量名，当前行数 = ' num2str(iLine)]);
            end
            %
            % 读取向量值
            Flag_CaseDone = 0;
            while(Flag_CaseDone == 0)
                tLine = fgetl(fid);
                iLine = iLine + 1;
                if( ~ischar(tLine))
                    fclose(fid);
                    error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
                end
                tLine = strtrim(tLine);
                if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
                    continue;
                end
                var = str2num(tLine);
                if(isfinite(var))
                    eval(['data.' varname '= var;']);
                    Flag_CaseDone = 1;
                else
                    fclose(fid);
                    error(['无效的变量值，应为一个向量，当前行数 = ' num2str(iLine)]);
                end
            end
        %
             %%%%%%%%%%%%%%%%%%%  end of case '!'   %%%%%%%%%%%%%%%%
        case '@'  % 矩阵数据块符号
            % 读取矩阵名MatrName
            MatrName = strtrim(tLine(2:end));
            iMatrix = iMatrix + 1;
            data.ListOfMatrix{iMatrix} = MatrName;
            try
                eval(['data.' MatrName '= [];']);
            catch
                fclose(fid);
                error(['无效的变量名，当前行数 = ' num2str(iLine)]);
            end
            % 读取矩阵维度Dim_
            Flag_DimDone = 0;
            while(Flag_DimDone == 0)
                tLine = fgetl(fid);
                iLine = iLine + 1;
                if( ~ischar(tLine))
                    fclose(fid);
                    error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
                end
                tLine = strtrim(tLine);
                if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
                    continue;
                end
                Dim_ = str2double(tLine);
                if( isscalar(Dim_) && isfinite(Dim_))
                    eval(['data.' MatrName '.Dim= Dim_;']);
                    Flag_DimDone = 1;
                else
                    fclose(fid);
                    error(['无效的矩阵维度值，当前行数 = ' num2str(iLine)]);
                end
            end
            %
            switch Dim_
                case 1 %读取一维矩阵数据块
                    % 读自变量
                    [tx, nx, vx, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.tx =   tx;' ]);
                    eval(['data.' MatrName '.nx =  nx;' ]);
                    eval(['data.' MatrName '.vx =  vx;' ]);
                    %
                    % 读因变量
                    [data2D iLine] = ReadMatrix2D(1, nx, fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.data =   data2D;' ]);
                    %
                    %%%%%%%%%%%%%%%%end of case 1%%%%%%%%%%
                case 2
                    % 读自变量
                    [tx, nx, vx, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.tx =   tx;' ]);
                    eval(['data.' MatrName '.nx =  nx;' ]);
                    eval(['data.' MatrName '.vx =  vx;' ]);
                    [ty, ny, vy, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.ty =   ty;' ]);
                    eval(['data.' MatrName '.ny =  ny;' ]);
                    eval(['data.' MatrName '.vy =  vy;' ]);
                    %
                    % 读因变量
                    [data2D iLine] = ReadMatrix2D(nx, ny, fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.data =   data2D;' ]);
                    %
                    %%%%%%%%%%%%%%%%end of case 2%%%%%%%%%%
                case 3
                    % 读自变量
                    [tx, nx, vx, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.tx =   tx;' ]);
                    eval(['data.' MatrName '.nx =  nx;' ]);
                    eval(['data.' MatrName '.vx =  vx;' ]);
                    [ty, ny, vy, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.ty =   ty;' ]);
                    eval(['data.' MatrName '.ny =  ny;' ]);
                    eval(['data.' MatrName '.vy =  vy;' ]);
                    [tz, nz, vz, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.tz =   tz;' ]);
                    eval(['data.' MatrName '.nz =  nz;' ]);
                    eval(['data.' MatrName '.vz =  vz;' ]);
                    %
                    % 读因变量
                    data3D = zeros(nx, ny, nz) * NaN;
                    for i = 1:nz
                        [data2D iLine] = ReadMatrix2D(nx, ny, fid, iLine); 
                        data3D(:, :, i) = data2D;
                    end
                    eval(['data.' MatrName '.data =   data3D;' ]);
                    %
                    %%%%%%%%%%%%%%%%end of case 3%%%%%%%%%%
                case 4
                    % 读自变量
                    [tx, nx, vx, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.tx =   tx;' ]);
                    eval(['data.' MatrName '.nx =  nx;' ]);
                    eval(['data.' MatrName '.vx =  vx;' ]);
                    [ty, ny, vy, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.ty =   ty;' ]);
                    eval(['data.' MatrName '.ny =  ny;' ]);
                    eval(['data.' MatrName '.vy =  vy;' ]);
                    [tz, nz, vz, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.tz =   tz;' ]);
                    eval(['data.' MatrName '.nz =  nz;' ]);
                    eval(['data.' MatrName '.vz =  vz;' ]);
                    [tw, nw, vw, iLine] = ReadVector(fid, iLine); %#ok<ASGLU>
                    eval(['data.' MatrName '.tw =   tw;' ]);
                    eval(['data.' MatrName '.nw =  nw;' ]);
                    eval(['data.' MatrName '.vw =  vw;' ]);
                    %
                    % 读因变量
                    data4D = zeros(nx, ny, nz, nw) * NaN;
                    for i = 1:nw
                        % 搜寻三维矩阵数据标志符（数据分章符#）
                        Flag_datachapter = 0;
                        while(Flag_datachapter == 0)
                            tLine = fgetl(fid);
                            iLine = iLine + 1;
                            if( ~ischar(tLine))
                                fclose(fid);
                                error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
                            end
                            tLine = strtrim(tLine);
                            if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
                                continue;
                            elseif(tLine(1) == '#')
                                Flag_datachapter = 1;
                            else
                                fclose(fid);
                                error(['读入数据章失败(未找到#)，当前行数 = ' num2str(iLine)]);
                            end
                        end
                        %
                        % 读取数据章
                        for j = 1:nz
                            [data2D iLine] = ReadMatrix2D(nx, ny, fid, iLine); 
                            data4D(:, :, j, i) = data2D;
                        end
                        %
                    end
                    eval(['data.' MatrName '.data =   data4D;' ]);
                    %
                    %%%%%%%%%%%%%%%%end of case 4%%%%%%%%%%
                otherwise
                    fclose(fid);
                    error(['无效的矩阵维度值，当前行数 = ' num2str(iLine)]);
            end
            %%%%%%%%%%%%%%%%%%%  end of case '@'   %%%%%%%%%%%%%%%%
        case '*'    % 文件控制符
            ctrlWord = strtrim(tLine(2:end));
            switch(ctrlWord)
                case 'EOF'
                    disp(['数据读取完毕！共读取标量数据' ,num2str(iScale),...
                        '个, 向量数据', num2str(iVector), ...
                        '个,矩阵数据', num2str(iMatrix),...
                        '个, 表达式', num2str(iEquation), '个。']);
                    break;
                    %%%%%%%%%%%% end of case 'EOF'   %%%%%%%%%%%%
                case 'SOF'
                    fclose(fid);
                    error(['文件开始符(*SOF)重复出现，当前行数 = ' num2str(iLine)]);
                    %%%%%%%%%%%% end of case 'SOF'   %%%%%%%%%%%%
                case 'EQUATION'
                    % 读取表达式名
                    Flag_EQL = 0;
                    while(Flag_EQL == 0)
                        tLine = fgetl(fid);
                        iLine = iLine + 1;
                        if( ~ischar(tLine))
                            fclose(fid);
                            error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
                        end
                        tLine = strtrim(tLine);
                        if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
                            continue;
                        end
                        EQL = tLine;
                        try
                            eval(['data.' EQL '=[];']);
                            iEquation = iEquation + 1;
                            data.ListOfEquation{iEquation} = EQL;
                            Flag_EQL = 1;
                        catch
                            fclose(fid);
                            error(['无效的表达式名，当前行数 = ' num2str(iLine)]);
                        end
                    end
                    %
                    % 读取表达式值
                    Flag_EQR = 0;
                    while(Flag_EQR == 0)
                        tLine = fgetl(fid);
                        iLine = iLine + 1;
                        if( ~ischar(tLine))
                            fclose(fid);
                            error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
                        end
                        tLine = strtrim(tLine);
                        if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
                            continue;
                        end
                        EQR = tLine;
                        eval(['data.' EQL '= EQR;']);
                        Flag_EQR = 1;
                    end
                    %
                    %%%%%%%%%%%% end of case 'EQUATION'   %%%%%%%%%%%%
                otherwise
                    fclose(fid);
                    error(['无效的控制字(*后接的字符串未定义)，当前行数 = ' num2str(iLine)]);
            end
            %%%%%%%%%%%%%%%%%%%  end of case '*'   %%%%%%%%%%%%%%%%
        otherwise
            fclose(fid);
            error(['无效的识别符，应为 % $ ! @ * 之一，当前行数 = ' num2str(iLine)]);
    end

end
fclose(fid);
end
%% 
function [name, nvar, vvar, iLine] = ReadVector(fid, iLine)
% 本子函数读取一个自变量向量
% 包含自变量名name，向量大小nvar，向量值vvar
% fid为数据文件句柄
% iLine为当前行数
%
%%%%%%%%%%%%%%%%%%%%%%%%%%
% 读自变量名
Flag_name = 0;
while(Flag_name == 0)
    tLine = fgetl(fid);
    iLine = iLine + 1;
    if( ~ischar(tLine))
        fclose(fid);
        error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
    end
    tLine = strtrim(tLine);
    if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
        continue;
    elseif(tLine(1) == '&')
        name = strtrim(tLine(2:end));
        try
            eval([name '= [];']);
        catch %#ok<*CTCH>
            fclose(fid);
            error(['无效的自变量名，当前行数 = ' num2str(iLine)]);
        end
        Flag_name = 1;
    else
        fclose(fid);
        error(['应先定义一个自变量名(&name)，当前行数 = ' num2str(iLine)]);
    end
end
%
% 读自变量向量大小
Flag_nvar = 0;
while(Flag_nvar == 0)
    tLine = fgetl(fid);
    iLine = iLine + 1;
    if( ~ischar(tLine))
        fclose(fid);
        error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
    end
    tLine = strtrim(tLine);
    if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
        continue;
    end
    nvar_ = str2double(tLine);
    if( isscalar(nvar_) && isfinite(nvar_) && nvar_ >0)
        nvar = floor(nvar_);
        Flag_nvar = 1;
    else
        fclose(fid);
        error(['无效的向量大小值，当前行数 = ' num2str(iLine)]);
    end
end
%
% 读自变量向量
Flag_vvar = 0;
while(Flag_vvar == 0)
    tLine = fgetl(fid);
    iLine = iLine + 1;
    if( ~ischar(tLine))
        fclose(fid);
        error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
    end
    tLine = strtrim(tLine);
    if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
        continue;
    end
    vvar_ = str2num(tLine); %#ok<ST2NM>
    if( length(vvar_) == nvar)
        vvar = vvar_;
        Flag_vvar = 1;
    else
        fclose(fid);
        error(['向量尺寸错误，应等于' num2str(nvar) '当前行数 = ' num2str(iLine)]);
    end
end
%
end
%% 
function [data iLine] = ReadMatrix2D(row, col, fid, iLine)
% 本子函数读取一个二维矩阵数据
% ========输入参数=========
% row:     矩阵行数              正整数
% col:      矩阵列数              正整数
% fid:      数据文件句柄
% iLine:    当前读取行数
% ========输出参数========
% data:   读取的矩阵
% iLine:  当前读取行数
%%%%%%%%%%%%%%%%%%%%%%%%%%
% 搜寻二维矩阵数据标志符（数据分页符=）
Flag_datapage = 0;
while(Flag_datapage == 0)
    tLine = fgetl(fid);
    iLine = iLine + 1;
    if( ~ischar(tLine))
        fclose(fid);
        error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
    end
    tLine = strtrim(tLine);
    if(isempty(tLine) || tLine(1) == '%')% 空行、注释行跳过
        continue;
    elseif(tLine(1) == '=')
        Flag_datapage = 1;
    else
        fclose(fid);
        error(['读入数据页失败(未找到=)，当前行数 = ' num2str(iLine)]);
    end
end
%
% 读取二维矩阵
data = zeros(row, col) * NaN;
for i = 1:row
    Flag_vvar = 0;
    while(Flag_vvar == 0)
        tLine = fgetl(fid);
        iLine = iLine + 1;
        if( ~ischar(tLine))
            fclose(fid);
            error(['指针已到文件末尾，未发现文件结束符*EOF，当前行数 = ' num2str(iLine)]);
        end
        tLine = strtrim(tLine);
        if(isempty(tLine))% 空行跳过
            continue;
        end
        vvar = str2num(tLine); %#ok<ST2NM>
        if( length(vvar) == col)
            data(i ,:) = vvar;
            Flag_vvar = 1;
        else
            fclose(fid);
            error(['数据页尺寸错误，应等于' num2str(row) ' * ' num2str(col) '当前行数 = ' num2str(iLine)]);
        end
    end
end
%

end