@echo off
setlocal DisableDelayedExpansion

:: 定义变量
set "REPO_URL=http://codebase.gaeaincloud.com/developers/LaViCServiceRemix.git"
set BRANCH=20250327
set CLONE_DIR=LaViCServiceRemix
set LOCAL_REPO=D:/java/01.software/20.maven/repository
:: Keep an optional environment token in Git's credential protocol.
set "GITLAB_CREDENTIAL_ARGS="
if defined GITLAB_TOKEN (
    set "LAVIC_GITLAB_CREDENTIAL=!f() { if test $1 = get; then printf 'username=oauth2\npassword='; printenv GITLAB_TOKEN; printf '\n'; fi; }; f"
    set "GITLAB_CREDENTIAL_ARGS=-c credential.%REPO_URL%.helper= --config-env=credential.%REPO_URL%.helper=LAVIC_GITLAB_CREDENTIAL"
)

:: 克隆代码
echo 开始克隆代码...
if exist "%CLONE_DIR%" (
    echo 目录 %CLONE_DIR% 已存在，尝试拉取最新代码...
    cd /d "%CLONE_DIR%"
    git %GITLAB_CREDENTIAL_ARGS% pull origin "%BRANCH%"
) else (
    echo 克隆仓库到 %CLONE_DIR%...
    git %GITLAB_CREDENTIAL_ARGS% clone -b "%BRANCH%" -- "%REPO_URL%" "%CLONE_DIR%"
    cd /d "%CLONE_DIR%"
)

:: 检查克隆是否成功
if %errorlevel% neq 0 (
    echo 克隆代码失败，请检查仓库地址和访问令牌！
    exit /b 1
)

:: 构建项目
echo 开始构建项目...
mvn clean package -Dmaven.repo.local="%LOCAL_REPO%"

:: 检查构建是否成功
if %errorlevel% neq 0 (
    echo 项目构建失败，请检查 Maven 配置和依赖！
    exit /b 1
)

:: 检查项目是否为多模块项目
findstr "<modules>" pom.xml >nul
if %errorlevel% neq 0 (
    echo 单体项目，正在查找生成的 JAR 包...
    for /r %%i in (*.jar) do (
        echo JAR 包已生成，路径为：%%i
    )
) else (
    echo 检测到多模块项目，正在查找生成的 JAR 包...
    for /r %%i in (*.jar) do (
        echo JAR 包已生成，路径为：%%i
    )
)

endlocal