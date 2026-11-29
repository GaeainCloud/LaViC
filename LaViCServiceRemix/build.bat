@echo off
chcp 65001
setlocal EnableDelayedExpansion

:: 定义变量
set CLONE_DIR=D:/firstday/lavic_service_V2.0
set LOCAL_REPO=D:/java/01.software/20.maven/repository
set GIT_REPO=git@codebase.gaeaincloud.com:developers/LaViCServiceRemix.git
set BRANCH=20250327

:: 设置错误处理
set "ERROR_LEVEL=0"

echo 当前工作目录: %CD%
echo 开始执行构建脚本...
echo 目标目录: %CLONE_DIR%
echo 目标分支: %BRANCH%
echo.

:: 创建本地仓库目录（如果不存在）
if not exist "%LOCAL_REPO%" (
    echo 创建 Maven 本地仓库目录: %LOCAL_REPO%
    mkdir "%LOCAL_REPO%"
)

:: 克隆或更新代码
echo 开始处理代码...
if exist "%CLONE_DIR%" (
    echo 目录 %CLONE_DIR% 已存在，更新代码...
    cd /d "%CLONE_DIR%"
    echo 更新远程仓库地址...
    git remote set-url origin %GIT_REPO%
    echo 拉取最新代码...
    git fetch origin
    git checkout %BRANCH%
    git pull origin %BRANCH%
) else (
    echo 目录 %CLONE_DIR% 不存在，开始克隆代码...
    git clone %GIT_REPO% "%CLONE_DIR%"
    cd /d "%CLONE_DIR%"
    git checkout %BRANCH%
)

:: 检查操作是否成功
if %errorlevel% neq 0 (
    set "ERROR_LEVEL=1"
    echo 操作失败，请检查仓库地址和 SSH 配置！
    echo 请确保您已经：
    echo 1. 配置了 SSH 密钥
    echo 2. 将 SSH 公钥添加到 GitLab
    echo 3. GitLab 服务器可以正常访问
    echo.
    echo 当前配置的仓库地址: %GIT_REPO%
    echo 当前选择的分支: %BRANCH%
    echo.
    echo 是否要检查 SSH 配置？
    set /p CHECK_SSH=请输入 Y 或 N: 
    if /i "%CHECK_SSH%"=="Y" (
        echo 检查 SSH 配置...
        ssh -T git@codebase.gaeaincloud.com
    )
    goto :error
)

:: 构建项目
echo.
echo 开始构建项目...
echo 使用 Maven 本地仓库: %LOCAL_REPO%
echo 当前目录: %CD%

:: 检查 pom.xml 是否存在
if not exist "pom.xml" (
    set "ERROR_LEVEL=1"
    echo 错误：未找到 pom.xml 文件！
    echo 当前目录: %CD%
    dir
    goto :error
)

:: 执行 Maven 构建
echo 执行 Maven 构建...
cmd /c mvn clean package -Dmaven.repo.local="%LOCAL_REPO%" -DskipTests -X
if %errorlevel% neq 0 (
    set "ERROR_LEVEL=1"
    echo 项目构建失败，请检查 Maven 配置和依赖！
    goto :error
)

:: 检查生成的 JAR 包
echo.
echo 检查生成的 JAR 包...
set JAR_FOUND=0

:: 检查各个模块的 JAR 包
for %%m in (lavic_gateway lavic_user lavic_core lavic_eval) do (
    echo 检查 %%m 模块...
    if exist "%%m\target\*.jar" (
        echo %%m 模块 JAR 包已生成：
        dir /b "%%m\target\*.jar"
        set JAR_FOUND=1
    ) else (
        echo 警告：%%m 模块未找到 JAR 包！
        echo 检查 target 目录内容：
        dir "%%m\target" 2>nul
    )
)

if %JAR_FOUND% equ 0 (
    set "ERROR_LEVEL=1"
    echo 未找到任何 JAR 包，请检查构建过程！
    echo 当前目录结构：
    dir /s /b
    goto :error
)

echo.
echo 构建完成！
echo 生成的 JAR 包位置：
for /r %%i in (*.jar) do (
    echo %%i
)

goto :end

:error
echo.
echo 构建过程中出现错误！
echo 错误代码: %ERROR_LEVEL%
echo 请检查以上错误信息。
echo.
echo 按任意键继续...
pause > nul
goto :end

:end
echo.
echo 脚本执行完成！
echo 按任意键继续...
pause > nul

:: 保持窗口打开
cmd /k

endlocal 