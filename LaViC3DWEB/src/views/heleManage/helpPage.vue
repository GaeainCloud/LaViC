<template>
    <div class="min-h-screen bg-white w-full" data-theme="gaea" style="overflow-y: auto;height: 100vh;"
        ref="helpPageContainer">
        <!-- 进度条 -->
        <div class="daisy-progress h-1 fixed top-0 left-0 w-full z-50 bg-gradient-to-r from-primary to-secondary"
            id="progress-bar"></div>

        <div class=" opacity-100 transition-opacity duration-1000">
            <!-- 主内容区域 -->
            <main class="container mx-auto px-6 py-6">
                <div class="relative overflow-hidden">
                    <!-- 浮动元素 -->
                    <div class="absolute inset-0 pointer-events-none overflow-hidden">
                        <div
                            class="absolute w-[300px] h-[300px] rounded-full opacity-10 blur-xl animate-float bg-primary -top-[100px] -right-[100px]">
                        </div>
                        <div
                            class="absolute w-[200px] h-[200px] rounded-full opacity-10 blur-xl animate-float bg-secondary -bottom-[50px] left-[30%] animation-delay-2">
                        </div>
                        <div
                            class="absolute w-[150px] h-[150px] rounded-full opacity-10 blur-xl animate-float bg-accent top-[40%] right-[10%] animation-delay-4">
                        </div>
                    </div>
                    <!-- 开始区域 -->
                    <section id="intro"
                        class="daisy-hero min-h-[300px] rounded-box mb-12 bg-base-100 shadow-xl relative overflow-hidden">
                        <div class="absolute inset-0 opacity-20 filter blur-sm z-0 bg-center bg-cover bg-no-repeat"
                            style="background-image: url('https://cdn.pixabay.com/photo/2023/08/06/17/13/roads-8173354_1280.jpg')">
                        </div>
                        <div class="pl-10 z-10 w-full text-left">
                            <div>
                                <h1
                                    class="text-4xl font-bold mb-4 bg-gradient-to-r from-primary to-secondary bg-clip-text text-transparent">
                                    帮助手册
                                </h1>
                                <p class="text-xl text-base-content opacity-80 mb-8">通过森林灭火案例引导，让您轻松了解仿真模型与想定流程的构建和评估
                                </p>
                                <div class="flex flex-col sm:flex-row gap-4">
                                    <button @click="openDoc('https://gaeaincloud.feishu.cn/wiki/H2YNwdHPOioRwzkHJXScqw88nlh')"
                                        class="daisy-btn daisy-btn-primary daisy-btn-outline daisy-btn-lg">
                                        <i class="fas fa-file-alt"></i>使用手册
                                    </button>
                                    <button @click="openDoc('https://gaeaincloud.feishu.cn/wiki/LCVuwRVV6in1oDkPDAFcFEWznJt')"
                                        class="daisy-btn daisy-btn-primary daisy-btn-outline daisy-btn-lg">
                                        <i class="fas fa-file-alt"></i>产品手册
                                    </button>
                                    <button @click="openDoc('https://gaeaincloud.feishu.cn/wiki/Cj5Iw0MjaiAq02kTvd9cvntYnmg')"
                                        class="daisy-btn daisy-btn-primary daisy-btn-outline daisy-btn-lg">
                                        <i class="fas fa-file-alt"></i>技术手册
                                    </button>
                                </div>
                            </div>
                        </div>
                    </section>

                    <!-- 工作流卡片区域 -->
                    <section id="workflow-1" class="space-y-8">
                        <!-- 工作流1卡片 -->
                        <div class="daisy-card bg-base-100 rounded-box shadow-xl overflow-hidden">
                            <div class="relative min-h-[150px] p-6 flex flex-col justify-end overflow-hidden">
                                <div class="absolute inset-0 bg-gradient-to-b from-black/40 to-black/70 z-0">
                                    <img src="https://cdn.pixabay.com/photo/2023/02/25/13/56/clouds-7813335_1280.jpg"
                                        class="w-full h-full object-cover opacity-60" alt="工作流1" />
                                </div>
                                <div class="relative z-10">
                                    <h2 class="text-2xl font-bold text-white">流程1：单个想定运行</h2>
                                    <p class="text-white/80 p-2">
                                        该流程用于构建单个想定，侧重于对仿真模型的构建和单个场景的仿真过程构建和评估的流程，适用于仿真过程展现。以低空无人机发现火源灭火的想定为例。该想定描述了3架大疆无人机从不同的位置垂直起飞后沿着路径巡航，某一架无人机发现森林火源后，由运5灭火飞机飞至火源位置执行灭火任务。
                                    </p>
                                </div>
                            </div>
                            <div class="p-6 border-1 border-base-300">
                                <div class="space-y-6">
                                    <!-- 步骤1 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">1</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center">
                                            <i class="fas fa-cubes text-primary mr-3"></i>构建仿真模型</h4>
                                        <div>
                                            <p>根据低空森林灭火的想定描述，需要构建3类仿真模型，分别是大疆无人机模型，运5灭火飞机模型和森林火源模型。在【仿真模型】-【我的模型】页面，新增模型，并根据森林灭火想定，对模型进行配置：
                                            </p>
                                            <div
                                                class="bg-base-200/30 p-4 rounded-lg  mt-4 mb-4">
                                                <h5 class="text-base font-medium mb-2 flex items-center">
                                                    <i class="fas fa-plane text-primary mr-2"></i>
                                                    大疆无人机模型
                                                </h5>
                                                <ul class="list-disc ml-6 space-y-2">
                                                    <li>配置无人机的飞行动力学和航行的任务路径，用于模拟无人机的巡航过程</li>
                                                    <li>配置无人机的感知特性：传感器，用于模拟无人机的探测的能力</li>
                                                    <li>配置无人机的动作指令，包括垂直起降、执行航点列的动作，用于模拟无人机相应的动作</li>
                                                </ul>
                                            </div>
                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/01_大疆无人机建模.mp4"
                                                        preload="metadata" title="大疆无人机建模" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                            <div
                                                class="bg-base-200/30 p-4 rounded-lg mt-4 mb-4">
                                                <h5 class="text-base font-medium mb-2 flex items-center"><i
                                                        class="fas fa-fire text-accent mr-2"></i>森林火源模型</h5>
                                                <ul class="list-disc ml-6 space-y-2">
                                                    <li>配置森林火源的动力学和路径，用于模拟森林火源的位置</li>
                                                    <li>配置森林火源的感知特性：回波，用于模拟真实物理世界是通过回波将信息传递给了探测源</li>
                                                    <li>配置森林火源的感知行为OODA，该OODA执行的脚本意义是，当遇到探测感知的事件的时候，该火源会生成产生回波的过程。</li>
                                                </ul>
                                            </div>
                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/02_案例森林火源建模.mp4"
                                                        preload="metadata" title="森林火源建模" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                            <div
                                                class="bg-base-200/30 p-4 rounded-lg mt-4 mb-4">
                                                <h5 class="text-base font-medium mb-2 flex items-center"><i
                                                        class="fas fa-plane text-secondary mr-2"></i>运5灭火飞机模型</h5>
                                                <ul class="list-disc ml-6 space-y-2">
                                                    <li>配置灭火飞机的动力学和航行的任务路径，模拟灭火飞机的执行任务过程</li>
                                                    <li>配置灭火飞机的动作指令，包括起飞、执行灭火任务的动作，用于模拟灭火飞机相应的动作</li>
                                                </ul>
                                            </div>
                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/03_运5无人机建模.mp4"
                                                        preload="metadata" title="运5无人机建模" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                        <div class="pt-4">
                                            <div
                                                class="bg-base-200/30 p-4 rounded-lg mt-4 mb-4">
                                                <h5 class="text-base font-medium mb-2 flex items-center"><i
                                                        class="fas fa-pen text-primary mr-2"></i>魔法功能：AI生成仿真模型框架</h5>
                                                <p class="mb-2">除上述可视化配置外，还可以通过AI的方式生成仿真模型框架，并在此基础上进行继续业务配置。自然语言描述示例：
                                                </p>
                                                <ul class="list-disc ml-6 space-y-2">
                                                    <li>示例1：生成一个运5灭火飞机的仿真模型。</li>
                                                    <li>示例2：新建运5灭火飞机的仿真模型，并带有线性动力学。</li>
                                                    <li>示例3：新建运5灭火飞机的仿真模型，并带有线性动力学。添加一个探测的感知域，感知域180张角覆盖。</li>
                                                </ul>
                                            </div>
                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/09_AI生成模型.mp4"
                                                        preload="metadata" title="AI生成模型" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                    </div>

                                    <!-- 步骤2 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">2</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-clone text-primary mr-3"></i>仿真模型实例化为实例</h4>
                                        <div>
                                            <p>分别根据仿真模型，生成多个实例，实例是运行在想定中的具体装备。根据森林灭火想定的描述，需要根据大疆无人机的仿真模型生成3个大疆无人机的实例，根据运5灭火飞机模型生成1个灭火飞机实例，根据森林火源模型生成1个森林火源。在【实例】-【我的实例】页面，新增实例。
                                            </p>

                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/04_实例生成.mp4"
                                                        title="实例生成" preload="metadata" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                    </div>

                                    <!-- 步骤3 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">3</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-puzzle-piece text-primary mr-3"></i>构建想定，将实例加入到想定中</h4>
                                        <div>
                                            <p>新建一个想定，并将森林灭火想定中用到的3个大疆无人机实例、1个运5灭火飞机实例和1个森林火源实例添加到想定中。在【想定】-【我的想定】页面，新增想定，并导入需要的实例。
                                            </p>
                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/05_构建森林灭火想定.mp4"
                                                        title="构建想定" preload="metadata" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                        <div class="pt-4">
                                        <div class="bg-base-200/30 p-4 rounded-lg mt-4 mb-4">
                                            <h5 class="text-base font-medium mb-2 flex items-center"><i
                                                    class="fas fa-pen text-primary mr-2"></i>魔法功能：AI生成想定框架</h5>
                                            <p class="mb-2">除上述可视化配置外，还可以通过AI的方式生成想定框架，并在此基础上进行继续业务配置。自然语言描述示例：  </p>
                                            <ul class="list-disc ml-6 space-y-2">
                                                <li>示例1：给运5灭火飞机生成一个实例。新建一个想定，将运5灭火飞机的实例加入到想定中，航行路径在大兴安岭附近。</li>
                                                <li>示例2：给运5灭火飞机生成一个实例。新疆一个想定，想定名字叫“AI生成想定案例”，将运5灭火飞机的实例加入到想定中，航行路径航行路径在大兴安岭附近。</li>
                                                <li>示例3：新建运5灭火飞机的仿真模型，并带有线性动力学。添加一个探测的感知域，感知域180张角覆盖。根据该仿真模型生成一个实例。新建一个想定，想定名字叫“AI生成想定案例”，将运5灭火飞机的实例加入到想定中，航行路径航行路径在大兴安岭附近。</li>
                                            </ul>
                                        </div>
                                        <div class="w-full flex justify-center">
                                            <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                <video src="../../assets/video/helpPageVideo/10_AI生成想定.mp4"
                                                    preload="metadata" title="AI生成想定" controlslist="nodownload" :disablePictureInPicture="true"
                                                    class="w-full h-full object-cover rounded-lg" controls></video>
                                            </div>
                                        </div>
                                    </div>
                                    </div>
                                    <!-- 步骤4 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative ">
                                        <div class="step-number">4</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-play text-primary mr-3"></i>启动运行该想定，实现人在回路的森林灭火</h4>
                                        <div>
                                            <p>启动森林灭火的想定，通过人在回路的方式，分别执行如下操作，查看运行态势：</p>
                                            <ol class="list-decimal ml-6 mt-4 space-y-2">
                                                <li>依次选择3架大疆无人机，执行"垂直起飞"的动作</li>
                                                <li>依次选择3架大疆无人机，执行"执行航点列"的动作</li>
                                                <li>等待仿真运行过程中，无人机发现森林火源的事件</li>
                                            </ol>
                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/06_运行态势.mp4"
                                                        title="运行态势" preload="metadata" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                    </div>

                                    <!-- 步骤5 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">5</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-robot text-primary mr-3"></i>AI参与想定，实现辅助决策</h4>
                                        <div>
                                            <p>在想定运行过程中，使用AI助手对想定态势进行分析，并进行辅助决策。在上述想定运行过程中，打开【AI】-【AI决策助手】，选择相应的运行后，提问下一步应该如何做。根据AI给出的指导建议，继续执行灭火任务。
                                            </p>

                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/07_AI决策.mp4"
                                                        title="AI辅助决策" preload="metadata" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                    </div>

                                    <!-- 步骤6 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">6</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-history text-primary mr-3"></i>运行结束后，查看回放或获取仿真数据</h4>
                                        <div>
                                            <p>停止仿真后，支持查看本次运行的结果回放，并保留本次运行的原始仿真过程数据，提供给用户下载使用。在【运行】-【运行记录】中，查看森林灭火的运行记录。
                                            </p>

                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/08_评估结果.mp4"
                                                        title="运行记录" preload="metadata" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                    </div>

                                    <!-- 步骤7 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">7</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-chart-line text-primary mr-3"></i>得到本次运行的评估结果</h4>
                                        <div>
                                            <p>在仿真运行过程中或停止仿真后，均可以通过AI问答的方式，对本次运行进行评估。在【AI】-【AI决策助手】中，通过自然语言的方式对本次运行进行结果评估（例如评估救援时间）。
                                            </p>

                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src="../../assets/video/helpPageVideo/08_评估结果.mp4"
                                                        title="评估结果" preload="metadata" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                    </div>
                                </div>
                            </div>
                        </div>

                        <!-- 工作流2卡片 -->
                        <div id="workflow-2" class="daisy-card bg-base-100 rounded-box shadow-xl overflow-hidden">
                            <div class="relative min-h-[150px] p-6 flex flex-col justify-end overflow-hidden">
                                <div class="absolute inset-0 bg-gradient-to-b from-black/40 to-black/70 z-0">
                                    <img src="https://cdn.pixabay.com/photo/2014/09/01/14/39/forest-fire-432870_1280.jpg"
                                        class="w-full h-full object-cover opacity-60" alt="工作流2" />
                                </div>
                                <div class="relative z-10">
                                    <h2 class="text-2xl font-bold text-white">流程2：大样本实验设计</h2>
                                    <p class="text-white/80 p-2">
                                        该流程用于批量构建想定的多个运行，侧重于对模型的参数调整进行实验，从而验证不同参数导致的不同仿真结果，并通过对比仿真结果，得到评估结果，可用于决策。适用于大样本的仿真数据实验。
                                    </p>
                                </div>
                            </div>
                            <div class="p-6 border-1 border-base-300">
                                <div class="space-y-6">
                                    <!-- 工作流2的步骤1 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative ">
                                        <div class="step-number">1</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-cubes text-primary mr-3"></i>构建仿真模型</h4>
                                        <div>
                                            <p>操作见"流程1：单个想定运行"。</p>
                                        </div>
                                    </div>

                                    <!-- 工作流2的步骤2 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">2</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-clone text-primary mr-3"></i>仿真模型实例化为实例</h4>
                                        <div>
                                            <p>操作见"流程1：单个想定运行"。</p>
                                        </div>
                                    </div>

                                    <!-- 工作流2的步骤3 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">3</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-puzzle-piece text-primary mr-3"></i>构建想定，将实例加入到想定中</h4>
                                        <div>
                                            <p>操作见"流程1：单个想定运行"。</p>
                                        </div>
                                    </div>

                                    <!-- 工作流2的步骤4 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">4</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-flask text-primary mr-3"></i>对想定进行实验设计配置，生成多组实验运行</h4>
                                        <div>
                                            <p>在【运行】-【实验配置】中，新增森林灭火想定的实验设计配置，选择根据不同的任务路径的参数，批量生成多组实验运行。</p>

                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src=""
                                                        title="实验设计配置" preload="metadata" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                    </div>

                                    <!-- 工作流2的步骤5 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">5</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-play-circle text-primary mr-3"></i>批量启动该组实验的运行，切换查看不同的态势
                                        </h4>
                                        <div>
                                            <p>在【运行】-【实验配置】中，点击选择【启动】，可批量启动多组实验运行，并切换查看态势。</p>

                                            <div class="w-full flex justify-center">
                                                <div class="bg-neutral/10 rounded-lg p-2  cursor-pointer mt-6">
                                                    <video src=""
                                                        title="实验运行" preload="metadata" controlslist="nodownload" :disablePictureInPicture="true"
                                                        class="w-full h-full object-cover rounded-lg" controls></video>
                                                </div>
                                            </div>
                                        </div>
                                    </div>

                                    <!-- 工作流2的步骤6 -->
                                    <div
                                        class="bg-base-200/30 p-6 rounded-lg relative">
                                        <div class="step-number">6</div>
                                        <h4 class="text-lg font-medium mb-4 flex items-center"><i
                                                class="fas fa-list-alt text-primary mr-3"></i>在运行列表中查看多个运行的回放及运行结果等信息
                                        </h4>
                                        <div>
                                            <p>见"流程1：单个想定运行"。</p>
                                        </div>
                                    </div>
                                </div>
                            </div>
                        </div>
                    </section>
                </div>
            </main>
        </div>
    </div>
</template>

<script setup>
import { onMounted, ref } from 'vue';

const helpPageContainer = ref(null);

onMounted(() => {
    // 滚动进度条
    const updateProgressBar = () => {
        if (helpPageContainer.value) {
            const container = helpPageContainer.value;
            const totalHeight = container.scrollHeight - container.clientHeight;
            const progress = container.scrollTop / totalHeight;
            document.getElementById('progress-bar').style.transform = `scaleX(${progress})`;
        }
    };

    // 监听容器内的滚动事件
    helpPageContainer.value.addEventListener('scroll', updateProgressBar);

    // 视频容器点击动画
    const videoContainers = document.querySelectorAll('.bg-neutral\\/10');
    videoContainers.forEach(container => {
        container.addEventListener('click', () => {
            const oldContent = container.innerHTML;
            container.innerHTML = '<p class="text-center">视频功能即将上线...</p>';
            container.style.backgroundColor = 'rgba(255, 0, 110, 0.1)';
            container.style.border = '1px dashed var(--secondary)';

            setTimeout(() => {
                container.innerHTML = oldContent;
                container.style.backgroundColor = '';
                container.style.border = '';
            }, 2000);
        });
    });
});

const openDoc = (url) => {
    window.open(url, '_blank');
};
const startLearning = () => {
    window.open('https://gaeaincloud.feishu.cn/wiki/PJGJwurfxiAl9AkRL8McdVSXn5c', '_blank');
}
</script>

<style scoped>
.animation-delay-2 {
    animation-delay: 2s;
}

.animation-delay-4 {
    animation-delay: 4s;
}

@keyframes float {

    0%,
    100% {
        transform: translate(0, 0);
    }

    33% {
        transform: translate(-20px, 20px);
    }

    66% {
        transform: translate(20px, -20px);
    }
}

.animate-float {
    animation: float 15s infinite ease-in-out;
}

.step-number {
    position: absolute;
    top: 1.5rem;
    right: 1.5rem;
    width: 1.5rem;
    height: 1.5rem;
    border-radius: 9999px;
    display: flex;
    justify-content: center;
    align-items: center;
    font-weight: bold;
    z-index: 999;
    color: white;
    background: linear-gradient(45deg, var(--color-primary), var(--color-secondary));
}

/* 工作流2步骤编号使用不同配色 */
#workflow-2 .step-number {
    background: linear-gradient(45deg, var(--color-secondary), var(--color-accent));
}

.hover\:rotate-30:hover {
    transform: rotate(30deg);
}
</style>