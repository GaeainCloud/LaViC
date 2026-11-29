<template>
  <div style="position: relative;" class="agentManage">
    <!-- <div v-if="isCheckDomain" style="position: absolute;top: 20px;left: 37.5rem;z-index: 9;">
      <a-button type="primary" @click="changeRotate(1)">上方</a-button>
      <a-button type="primary" @click="changeRotate(2)" style="margin-left: 20px;">下方</a-button>
      <a-button type="primary" @click="changeRotate(3)" style="margin-left: 20px;">平行</a-button>
    </div> -->
    <div v-if="selectSubAgentModel || selectedKeys.length > 1" class="controlClass">
      <a-tooltip>
        <template #title>平移</template>
        <a-button shape="circle" @click="checkControlType('translate')">
          <template #icon>
            <svg t="1705302037786" class="icon" viewBox="0 0 1024 1024" version="1.1" xmlns="http://www.w3.org/2000/svg"
              p-id="1508" width="28" height="28">
              <path
                d="M486.4 776.533333v-213.333333H247.466667v106.666667L85.333333 512l162.133334-162.133333V512h238.933333V247.466667H349.866667L512 85.333333l162.133333 162.133334h-132.266666V512h238.933333V349.866667L938.666667 512l-162.133334 162.133333v-106.666666h-238.933333v213.333333h132.266667L512 938.666667l-162.133333-162.133334h136.533333z"
                p-id="1509"></path>
            </svg>
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip>
        <template #title>旋转</template>
        <a-button shape="circle" @click="checkControlType('rotate')">
          <template #icon>
            <svg t="1705302128829" class="icon" viewBox="0 0 1024 1024" version="1.1" xmlns="http://www.w3.org/2000/svg"
              p-id="2520" width="28" height="28">
              <path
                d="M571.284211 754.526316l264.08421-158.989474s2.694737 0 2.694737-2.694737l2.694737-2.694737v-2.694736-2.694737-2.694737V153.6v-2.694737-2.694737-2.694737-2.694736-2.694737s0-2.694737-2.694737-2.694737H835.368421h-2.694737-2.694737L428.463158 35.031579h-2.694737-2.694737-2.694737-2.694736-2.694737-2.694737-2.694737L169.768421 202.105263s-2.694737 0-2.694737 2.694737v2.694737s0 2.694737-2.694737 2.694737v2.694737C161.684211 215.578947 161.684211 215.578947 161.684211 218.273684V652.126316l2.694736 2.694737s2.694737 0 2.694737 2.694736h5.389474L555.115789 754.526316h5.389474c2.694737 0 5.389474 0 5.389474-2.694737 2.694737 2.694737 2.694737 2.694737 5.389474 2.694737-2.694737 0 0 0 0 0zM425.768421 113.178947c10.778947 0 18.863158-8.084211 18.863158-18.863158v-16.168421L778.778947 161.684211l-223.663158 153.6-113.178947-35.031579c-2.694737-8.084211-8.084211-16.168421-18.863158-16.168421-5.389474 0-10.778947 2.694737-13.473684 5.389473l-188.631579-56.589473L404.210526 88.926316v5.389473c2.694737 10.778947 10.778947 18.863158 21.557895 18.863158zM598.231579 485.052632l-18.863158-5.389474v-134.736842L805.726316 188.631579v363.789474l-13.473684-5.389474c-10.778947-2.694737-21.557895 2.694737-24.252632 13.473684-2.694737 10.778947 2.694737 18.863158 10.778947 24.252632l-199.410526 121.263158v-185.936842l8.084211 2.694736h5.389473c8.084211 0 16.168421-5.389474 18.863158-13.473684 2.694737-10.778947-2.694737-21.557895-13.473684-24.252631zM226.357895 603.621053c-5.389474-8.084211-18.863158-10.778947-26.947369-2.694737h-2.694737V245.221053l207.494737 64.673684v37.726316c0 10.778947 8.084211 18.863158 18.863158 18.863158s18.863158-8.084211 18.863158-18.863158v-26.947369L538.947368 350.315789v118.568422l-8.08421-2.694737c-10.778947-2.694737-21.557895 2.694737-24.252632 13.473684s2.694737 21.557895 13.473685 24.252631l18.863157 5.389474v204.8l-320.673684-80.842105h2.694737c10.778947-8.084211 10.778947-21.557895 5.389474-29.642105z"
                p-id="2521"></path>
              <path
                d="M406.905263 220.968421c0 10.778947 8.084211 18.863158 18.863158 18.863158s18.863158-8.084211 18.863158-18.863158V156.294737c0-10.778947-8.084211-18.863158-18.863158-18.863158s-18.863158 8.084211-18.863158 18.863158v64.673684zM272.168421 587.452632c5.389474 0 8.084211 0 10.778947-2.694737l59.284211-48.505263c8.084211-5.389474 10.778947-18.863158 2.694737-26.947369-5.389474-8.084211-18.863158-10.778947-26.947369-2.694737l-59.28421 48.505263c-8.084211 5.389474-10.778947 18.863158-2.694737 26.947369 5.389474 2.694737 10.778947 5.389474 16.168421 5.389474zM393.431579 493.136842c5.389474 0 8.084211 0 10.778947-2.694737l24.252632-18.863158 29.642105 8.084211h5.389474c8.084211 0 16.168421-5.389474 18.863158-13.473684 2.694737-10.778947-2.694737-21.557895-13.473684-24.252632l-24.252632-8.08421v-26.947369c0-10.778947-8.084211-18.863158-18.863158-18.863158s-18.863158 8.084211-18.863158 18.863158v32.336842l-24.252631 18.863158c-8.084211 5.389474-10.778947 18.863158-2.694737 26.947369 2.694737 5.389474 8.084211 8.084211 13.473684 8.08421zM652.126316 541.642105l64.673684 21.557895h5.389474c8.084211 0 16.168421-5.389474 18.863158-13.473684 2.694737-10.778947-2.694737-21.557895-13.473685-24.252632l-64.673684-21.557895c-10.778947-2.694737-21.557895 2.694737-24.252631 13.473685s2.694737 21.557895 13.473684 24.252631zM910.821053 441.936842c-8.084211-8.084211-18.863158-8.084211-26.947369 0s-8.084211 18.863158 0 26.947369c43.115789 43.115789 67.368421 94.315789 67.368421 145.515789 0 132.042105-148.210526 247.915789-353.010526 272.168421-10.778947 0-18.863158 10.778947-16.168421 21.557895 0 10.778947 8.084211 16.168421 18.863158 16.168421h2.694737c223.663158-26.947368 388.042105-158.989474 388.042105-309.894737-2.694737-61.978947-29.642105-121.263158-80.842105-172.463158zM512 910.821053v-2.694737-2.694737-2.694737s0-2.694737-2.694737-2.694737v-2.694737l-45.810526-59.28421c-5.389474-8.084211-18.863158-10.778947-26.947369-2.694737-8.084211 5.389474-10.778947 18.863158-2.694736 26.947368l21.557894 26.947369c-8.084211 0-16.168421-2.694737-24.252631-2.694737C220.968421 862.315789 72.757895 746.442105 72.757895 614.4c0-48.505263 18.863158-94.315789 56.589473-134.736842 5.389474-8.084211 5.389474-21.557895-2.694736-26.947369-8.084211-8.084211-18.863158-5.389474-26.947369 2.694737-43.115789 48.505263-64.673684 102.4-64.673684 158.989474 0 150.905263 161.684211 282.947368 388.042105 309.894737 10.778947 0 21.557895 2.694737 32.336842 2.694737l-24.252631 32.336842c-5.389474 8.084211-5.389474 18.863158 2.694737 26.947368 2.694737 2.694737 8.084211 5.389474 10.778947 5.389474 5.389474 0 10.778947-2.694737 16.168421-8.084211l45.810526-59.28421v-2.694737-2.694737-2.694737c2.694737-2.694737 5.389474-2.694737 5.389474-5.389473z"
                p-id="2522"></path>
            </svg>
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="selectedKeys.length > 1">
        <template #title>X轴操作</template>
        <a-button shape="circle" @click="alignEntity('X')">
          <template #icon>
            <img style="width:1.4rem;" src="/img/X-op.svg" />
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="selectedKeys.length > 1">

        <template #title>Y轴操作</template>
        <a-button shape="circle" @click="alignEntity('Y')">

          <template #icon>
            <img style="width:1.4rem;" src="/img/Y-op.svg" />
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="selectedKeys.length > 1">
        <template #title>Z轴操作</template>
        <a-button shape="circle" @click="alignEntity('Z')">
          <template #icon>
            <img style="width:1.4rem;" src="/img/Z-op.svg" />
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="selectedKeys.length > 1">
        <template #title>滚转轴操作</template>
        <a-button shape="circle" @click="alignEntity('roll')">
          <template #icon>
            <img style="width:1.4rem;" src="/img/X-A.svg" />
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="selectedKeys.length > 1">

        <template #title>俯仰轴操作</template>
        <a-button shape="circle" @click="alignEntity('pitch')">

          <template #icon>
            <img style="width:1.4rem;" src="/img/Y-A.svg" />
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="selectedKeys.length > 1">

        <template #title>方位轴操作</template>
        <a-button shape="circle" @click="alignEntity('yaw')">

          <template #icon>
            <img style="width:1.4rem;" src="/img/Z-A.svg" />
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="selectedKeys.length > 1">
        <template #title>取消多选</template>
        <a-button shape="circle" @click="removeMultiple">
          <template #icon>
            <CloseOutlined />
          </template>
        </a-button>
      </a-tooltip>
    </div>
    <div class="leftSilde">
      <!-- draggable  class="draggable-tree"-->
      <a-directory-tree v-model:expandedKeys="expandedKeys" v-model:selectedKeys="selectedKeys"
        @select="changeAgentTree" multiple @drop="onDrop" expandAction="dblclick" block-node
        :tree-data="agentConfigArray">
        <template #switcherIcon="{ switcherCls }"><down-outlined :class="switcherCls" /></template>
        <!-- <template v-for="node in agentConfigArray[0].children" :key="node.key"></template> -->
        <template v-slot:vardefsIcon>
          <img style="width:1rem;" src="/img/vardef.svg" />
        </template>
        <template v-slot:radarIcon>
          <img style="width:1rem;" src="/img/radar.svg" />
        </template>
        <template v-slot:abstmodelIcon>
          <img style="width:1rem;" src="/img/abstmodel.svg" />
        </template>
        <template v-slot:subagentsIcon>
          <img style="width:1rem;" src="/img/subagents.svg" />
        </template>
        <template v-slot:dynamicsIcon>
          <img style="width:1rem;" src="/img/dynamics.svg" />
        </template>
        <template v-slot:fencesIcon>
          <img style="width:1rem;" src="/img/fences.svg" />
        </template>
        <template v-slot:missionPathIcon>
          <img style="width:1rem;" src="/img/mission-path.svg" />
        </template>
        <template v-slot:poiIcon>
          <img style="width:1rem;" src="/img/poi.svg" />
        </template>
        <template v-slot:oodaIcon>
          <img style="width:1rem;" src="/img/ooda.svg" />
        </template>
        <template v-slot:treeIcon>
          <img style="width:1rem" src="/img/BehaviorTree.svg" />
        </template>
        <template v-slot:doctrine>
          <img style="width:1rem" src="/img/Doctrine.svg" />
        </template>
        <template v-slot:CognitiveModel>
          <img style="width:1rem" src="/img/CognitiveModel.svg" />
        </template>
        <template v-slot:Commstack>
          <img style="width:1rem" src="/img/Commstack.svg" />
        </template>
        <template v-slot:evaluationIndicatorsIcon>
          <img style="width:1rem" src="/img/EvalIndex.svg" />
        </template>
        <template v-if="statusType == 'update'" #title="{ key: treeKey, title }">
          <a-dropdown :trigger="['contextmenu']">
            <div
              v-if="(treeKey == '9-1' || treeKey == '5-1' || treeKey == '8-1' || treeKey == '6-1' || treeKey == '9-1' || treeKey == '10-1' || treeKey == '1-1' || treeKey == '11-1' || treeKey == '12-1' || treeKey == '13-1' || treeKey == '4-1' || treeKey == '15-1' || treeKey == '3-1' || treeKey == '16-1')">
              {{ title }}
              <a-button v-if="statusType == 'update'" type="text" @click.stop="onContextMenuClick(treeKey)">
                <img style="width:1rem" src="/img/add.svg" />
              </a-button>
            </div>
            <div v-else>{{ title }}</div>
            <template
              v-if="treeKey == '9-1' || treeKey == '5-1' || treeKey == '8-1' || treeKey == '6-1' || treeKey == '9-1' || treeKey == '10-1' || treeKey == '1-1' || treeKey == '11-1' || treeKey == '12-1' || treeKey == '13-1' || treeKey == '4-1' || treeKey == '15-1' || treeKey == '16-1'"
              #overlay>
              <a-menu v-if="statusType == 'update'" @click="({ key: menuKey }) => onContextMenuClick(treeKey, menuKey)">
                <a-menu-item v-if="treeKey == '9-1'" key="1">新增动作/指令</a-menu-item>
                <a-menu-item v-else-if="treeKey == '10-1'" key="2">新增感知行为</a-menu-item>
                <a-menu-item v-else-if="treeKey == '8-1'" key="3">新增参数</a-menu-item>
                <a-menu-item v-else-if="treeKey == '3-1'" key="10">新增动力学</a-menu-item>
                <a-menu-item v-else-if="treeKey == '6-1'" key="4">新增兴趣点（POI）</a-menu-item>
                <a-menu-item v-else-if="treeKey == '9-1'" key="5">新增约束围栏</a-menu-item>
                <a-menu-item v-else-if="treeKey == '5-1'" key="6">新增任务路径</a-menu-item>
                <a-menu-item v-else-if="treeKey == '4-1'" key="14">新增感知范围</a-menu-item>
                <a-menu-item v-else-if="treeKey == '1-1'" key="7">新增子实体</a-menu-item>
                <a-menu-item v-else-if="treeKey == '11-1'" key="8">新增树</a-menu-item>
                <a-menu-item v-else-if="treeKey == '12-1'" key="9">新增条令</a-menu-item>
                <a-menu-item v-else-if="treeKey == '13-1'" key="13">新增协议</a-menu-item>
                <a-menu-item v-else-if="treeKey == '15-1'" key="15">新增时空标注</a-menu-item>
                <a-menu-item v-else-if="treeKey == '16-1'" key="16">新增评估指标</a-menu-item>
              </a-menu>
            </template>
            <template v-else-if="treeKey.startsWith('1-1-')" #overlay>
              <a-menu @click="({ key: menuKey }) => addSubAgentOffset(treeKey, menuKey)">
                <a-menu-item key="1">添加子项配置</a-menu-item>
                <a-menu-item key="2">删除</a-menu-item>
              </a-menu>
            </template>
            <template
              v-else-if="treeKey != '2-1' && treeKey != '10-1' && treeKey != '1-1' && treeKey != '5-1' && treeKey != '4-1' && treeKey != '3-1' && treeKey != '6-1' && treeKey != '8-1' && treeKey != '9-1' && treeKey != '7-1' && treeKey != '11-1' && treeKey != '12-1' && treeKey != '15-1' && treeKey != '3-1' && treeKey != '16-1'"
              #overlay>
              <a-menu>
                <a-menu-item @click="clickRemove(treeKey, 1)" key="1">删除</a-menu-item>
              </a-menu>
            </template>
          </a-dropdown>
        </template>
      </a-directory-tree>
    </div>
    <div style="height: 100%;width: 100%;position: relative;">
      <loading-outlined style="font-size: 30px;position: absolute;top: 48%;left: 50%;" v-show="loadingThree" />
      <div ref="container" v-if="route.query.type == 'Instagent' && isOODAofAxns != 6 && isOODAofAxns != 8"
        class="three-container">
        <canvas ref="canvas" id="equip-model" style="height: 100%;width: 100%;" @drop="drop" @dragover.prevent></canvas>
      </div>
      <addWaypoints v-else @wayPointsLineData="wayPointsLineData" style="height:calc(99% + 50px)"
        @initMapViewer="initMapViewer" :initPosition="initPosition" :isShowLabels="isShowLabels" ref="wayPRef"
        @linePointData="linePointData">
      </addWaypoints>
      <div v-if="isAddAgent" class="bottomDrop">
        <div v-for="(item, index) in sonModelList" :key="item.key" :style="index == 0 ? [{ marginLeft: 0 }] : ''"
          ref="draggableDiv" class="draggable-div" @dragstart="startDrag(index, $event)" @dragend="endDrag"
          draggable="true" @click="toggleModelAxis(index)">
          <img src="/img/radar.svg" style="margin-top: 20px;" v-if="item.name == '感知范围集合'" alt="" srcset="">
          <img src="/img/radarblack.svg" v-else alt="" style="margin-top: 25px;width: 24px;" srcset="">
          <p style="padding-top: 5px">{{ item.name }}</p>
        </div>
      </div>
    </div>
    <!--  -->
    <!-- 点击新增后的表单 -->
    <a-drawer width="40%" :mask="false" :title="configTitle"
      :visible="isOODAofAxns != 0 && isOODAofAxns !== 16 && isOODAofAxns !== 7 && isOODAofAxns !== 2 && isOODAofAxns !== 17 && isOODAofAxns !== 1 && isOODAofAxns !== 14 && isOODAofAxns !== 13 && isOODAofAxns !== 9 && isOODAofAxns !== 18"
      @close="closeDrawer" :destroyOnClose="false">
      <!-- agent表单 -->
      <a-form v-if="isOODAofAxns == 3" :model="agentConfig" :label-col="{ style: { width: '160px', } }" name="basic"
        :rules="agentRules" autocomplete="off">
        <a-form-item>
          <template #label>
            <!-- 自定义label内容 -->
            <span style="color: red;">*</span>
            <span>{{ $t('message.agentKey') }}</span>
          </template>
          <a-input disabled v-model:value="agentConfig.agentKey" />
        </a-form-item>
        <a-form-item name="agentKeyword" label="标识符名称">
          <a-input @input="validateInput3" placeholder="以字母开头" v-model:value="agentConfig.agentKeyword" />
        </a-form-item>
        <a-form-item name="agentName" :label="$t('message.agentName')">
          <a-input @input="changTreeNodeName(agentConfig.agentName)" v-model:value="agentConfig.agentName" />
        </a-form-item>
        <a-form-item name="agentNameI18n" :label="$t('message.agentNameI18n')">
          <a-input v-model:value="agentConfig.agentNameI18n" />
        </a-form-item>
        <a-form-item>
          <template #label>
            <!-- 自定义label内容 -->
            <span style="color: red;">*</span>
            <span>{{ $t('message.agentType') }}</span>
          </template>
          <a-radio-group disabled v-model:value="agentConfig.agentType">
            <a-radio :value="'Instagent'">装备智能体</a-radio>
            <a-radio :value="'Scene'">场景智能体</a-radio>
          </a-radio-group>
        </a-form-item>
        <div>
          <a-form-item label="AgentUsageLabel">
            <a-input v-model:value="agentConfig.agentUsageLabel" />
          </a-form-item>
        </div>
        <a-form-item name="agentCamp" label="参与方">
          <a-select v-model:value="agentConfig.agentCamp" style="width: 100%;" @change="agentCampChange">
            <a-select-option v-for="(item) in selectcampList" :key="item.campSig" :value="item.campSig">
              <div style="display:flex;align-items: center;">
                <img style="width:1rem;margin-right: 10px;" :src="item.campIcon" />
                <span>{{ item.campName }}</span>
              </div>
            </a-select-option>
          </a-select>
        </a-form-item>
        <a-form-item>
          <template #label>
            <!-- 自定义label内容 -->
            <span style="color: red;">*</span>
            <span>装备分类</span>
          </template>
          <!-- 自定义label -->
          <agentJetds :jetdsList="agentConfig.agentJetdsCodes" :axnList='filteredAxnList' />
        </a-form-item>
        <a-form-item name="modelUrlSlim" label="三维模型低模">
          <a-select ref="select" v-model:value="agentConfig.modelUrlSlim" style="width: 100%;" show-search
            :filter-option="false" @search="onSearch" @change="changeModelUrlSlim">
            <a-select-option v-for="(item) in modelUrlList" :key="item.sig" :value="item.sig">{{ item.modelName
              }}</a-select-option>
          </a-select>
        </a-form-item>
        <a-form-item label="三维模型中模">
          <a-input v-model:value="agentConfig.modelUrlMedium" />
        </a-form-item>
        <a-form-item label="三维模型高模">
          <a-input v-model:value="agentConfig.modelUrlFat" />
        </a-form-item>
        <a-form-item :label="$t('message.visionModel')">
          <a-input v-model:value="agentConfig.modelUrlPAK" />
        </a-form-item>
        <!-- <a-form-item label="modelAbstracted">
              <a-input v-model:value="agentConfig.modelAbstracted" />
            </a-form-item> -->
        <a-form-item label="二维系列标识名称">
          <a-select ref="select" v-model:value="agentConfig.symbolSeries" allowClear placeholder="请选择二维系列标识名称"
            @change="handleChange">
            <a-select-option v-for="(item) in mapIconTypeList" :key="item.id" :value="item.id">{{ item.iconType
              }}</a-select-option>
          </a-select>
        </a-form-item>
        <a-form-item label="二维系列标识链接">
          <!-- 暂时禁用，后续需要切换iconType进行切换显示，应该不显示链接，应该显示出图片 -->
          <a-input :disabled="true" v-model:value="agentConfig.symbolName" />
        </a-form-item>
        <!-- <a-form-item label="clusterComms">
              <a-input v-model:value="agentConfig.clusterComms" />
            </a-form-item> -->
        <a-form-item label="进近距离">
          <a-row>
            <a-col :span="23">
              <a-input-number style="width:100%;" v-model:value="agentConfig.stopCond.vicinityDist" />
              <!-- <a-input v-model:value="" /> -->
            </a-col>
            <a-col :span="1">
              &nbsp;m
            </a-col>
          </a-row>
        </a-form-item>
        <a-form-item label="是否使用情报板">
          <a-switch v-model:checked="agentConfig.useIb" checked-children="是" un-checked-children="否" />
        </a-form-item>
        <!-- <a-form-item label="axnViewDetails">
              <a-input v-model:value="agentConfig.axnViewDetails" />
            </a-form-item> -->
        <a-form-item label="智能体描述">
          <a-textarea v-model:value="agentConfig.agentDesc" placeholder="please input text" :rows="4" />
        </a-form-item>
      </a-form>
      <!-- 通信协议栈 -->
      <a-form v-if="isOODAofAxns == 15" :model="treeConfig" :label-col="{ style: { width: '160px', } }" name="basic"
        autocomplete="off">
        <protocolStack :protocolConfig="protocolConfig" :commStackConfig="commStackConfig"></protocolStack>
      </a-form>
      <a-form v-if="isOODAofAxns == 4" :model="fldmdsConfig" :label-col="{ style: { width: '220px', } }" name="basic"
        :rules="fldmRules" autocomplete="off">
        <div style="text-align: center;">
          <img src="/img/fldmd.gif" style="height: 200px;" alt="" srcset="">
        </div>
        <a-form-item>
          <template #label>
            <span style="color: red;">*</span>
            <span>感知范围集合Id</span>
          </template>
          <a-input disabled v-model:value="fldmdsConfig.fldmdkey" />
        </a-form-item>
        <a-form-item name="fldmdName" label="感知范围集合名称">
          <a-input v-model:value="fldmdsConfig.fldmdName" />
        </a-form-item>
        <a-form-item name="fldmdNameI18n" label="感知范围集合国际化名称(中文)">
          <a-input v-model:value="fldmdsConfig.fldmdNameI18n" />
        </a-form-item>
        <a-form-item name="fldmdkwd" label="感知范围集合关键字">
          <a-input @input="validatefldmdkwd()" v-model:value="fldmdsConfig.fldmdkwd" />
        </a-form-item>
        <a-form-item label="x轴偏移（m）">
          <a-input @change="changeFldmdPosition(fldmdsConfig.offsetx, fldmdsConfig.offsety, fldmdsConfig.offsetz)"
            v-model:value="fldmdsConfig.offsetx" />
        </a-form-item>
        <a-form-item label="y轴偏移（m）">
          <a-input @change="changeFldmdPosition(fldmdsConfig.offsetx, fldmdsConfig.offsety, fldmdsConfig.offsetz)"
            v-model:value="fldmdsConfig.offsety" />
        </a-form-item>
        <a-form-item label="z轴偏移（m）">
          <a-input @change="changeFldmdPosition(fldmdsConfig.offsetx, fldmdsConfig.offsety, fldmdsConfig.offsetz)"
            v-model:value="fldmdsConfig.offsetz" />
        </a-form-item>
        <a-form-item label="朝向">
          <a-select ref="select" v-model:value="fldmdsConfig.orient" style="width: 300px">
            <a-select-option :value="1">向上</a-select-option>
            <a-select-option :value="0">水平</a-select-option>
            <a-select-option :value="-1">向下</a-select-option>
            <a-select-option :value="2">沿路径</a-select-option>
          </a-select>
        </a-form-item>
        <a-form-item>
          <template #label>
            <!-- <span style="color: red;">*&nbsp;</span> -->
            <span>是否为主动场</span>
            <a-tooltip>
              <template #title>标识感知域主体是否处于主动状态，“是”表示主动发起行为，“否”表示被动响应。</template>
              <span style="cursor:pointer;margin-left: 5px">
                <InfoCircleTwoTone />
              </span>
            </a-tooltip>
          </template>
          <a-radio-group v-model:value="fldmdsConfig.passive">
            <a-radio :value="true">是</a-radio>
            <a-radio :value="false">否</a-radio>
          </a-radio-group>
        </a-form-item>
        <a-form-item label="传感融合单元插件名称">
          <a-select v-model:value="fldmdsConfig.sensorFusionUnit" show-search allowClear placeholder="请选择传感单元"
            :options="fldmdsOptions" @focus="fldmdsFocus"
            @change="fldmdsChange(fldmdsConfig.sensorFusionUnit, fldmdsConfig)" />
        </a-form-item>
        <a-form-item label="传感融合单元插件配置">
          <Codemirror ref="cm1" @codeValue="codeValuefldmdsConfigSettings" :place="'请输入json配置'"
            :codeM="fldmdsConfig.sensorFusionUnitSettings" :SettingsContent="false" :JsonContent="true"></Codemirror>
        </a-form-item>
      </a-form>
      <!-- 感知范围form表单 -->
      <div v-if="isOODAofAxns == 5">
        <div style="text-align: center;">
          <img src="/img/domain.gif" v-if="domainConfig.frqusage != 253" style="height: 200px;" alt="" srcset="">
          <img src="/img/domain253.gif" v-else style="height: 200px;" alt="" srcset="">
        </div>
        <a-tabs>
          <a-tab-pane key="1" tab="通用配置">
            <a-form :rules="domainRules" ref="flmdsRef" :model="domainConfig"
              :label-col="{ style: { width: '190px', } }" name="basic" autocomplete="off">
              <a-form-item name="phyconf" label="物理配置">
                <!-- <a-input v-model:value="domainConfig.sensorCorePlugin" /> -->
                <a-select v-model:value="domainConfig.phyconf" @change="changeEmgwptyOrsndwpty">
                  <!-- <a-select-option :value="0">无设置</a-select-option> -->
                  <a-select-option :value="1">电磁波</a-select-option>
                  <a-select-option :value="0">机械波</a-select-option>
                </a-select>
              </a-form-item>
              <a-form-item name="mode" label="初始工作模式">
                <a-select v-model:value="domainConfig.mode">
                  <a-select-option :value="-999">休眠</a-select-option>
                  <a-select-option :value="0">搜索</a-select-option>
                  <a-select-option :value="10">粗跟踪</a-select-option>
                  <a-select-option :value="11">精跟踪</a-select-option>
                  <a-select-option :value="20">失跟处理</a-select-option>
                  <a-select-option :value="999">反射回波</a-select-option>
                </a-select>
              </a-form-item>
              <a-form-item name="sensorCorePlugin" label="感知插件名称">
                <!-- <a-input v-model:value="domainConfig.sensorCorePlugin" /> -->
                <a-select v-model:value="domainConfig.sensorCorePlugin" show-search allowClear placeholder="请选择感知插件名称"
                  :options="EngineOptions" @focus="EngineFocus"
                  @change="sensorPluginChange(domainConfig.sensorCorePlugin, domainConfig)" />
              </a-form-item>
              <a-form-item label="感知插件配置">
                <!-- <a-textarea v-model:value="domainConfig.sensorCorePluginSettings" : rows="4" /> -->
                <Codemirror ref="cm1" @codeValue="codeValuedomainSettings" :place="'请输入json配置'"
                  :codeM="domainConfig.sensorCorePluginSettings" :SettingsContent="false"></Codemirror>
              </a-form-item>
              <a-form-item>
                <template #label>
                  <span>场景放置偏转方位角（°）</span>
                  <a-tooltip>
                    <template #title>具体的场景配置俯仰方位取值，与具体动力学配置有关</template>
                    <span style="cursor:pointer;margin-left: 5px">
                      <InfoCircleTwoTone />
                    </span>
                  </a-tooltip>
                </template>
                <a-input v-model:value="domainConfig.azimuth" />
              </a-form-item>
              <a-form-item>
                <template #label>
                  <span>场景放置偏转俯仰角（°）</span>
                  <a-tooltip>
                    <template #title>具体的场景配置俯仰方位取值，与具体动力学配置有关</template>
                    <span style="cursor:pointer;margin-left: 5px">
                      <InfoCircleTwoTone />
                    </span>
                  </a-tooltip>
                </template>
                <a-input v-model:value="domainConfig.pitch" />
              </a-form-item>
              <!-- <a-form-item label="滚转角（°）">
                <a-input v-model:value="domainConfig.pitch" />
              </a-form-item> -->
              <a-form-item label="俯仰张角（°）">
                <a-input-number @blur="changeCirclePitch(domainConfig.dpch, selectedKeys[0])" :min="0" :max="180"
                  :step="0.0000001" style="width: 100%;" v-model:value="domainConfig.dpch" />
              </a-form-item>
              <a-form-item label="方位张角（°）">
                <a-input-number :min="0" :max="360" @blur="changeCircleDazm(domainConfig.dazm, selectedKeys[0])"
                  :step="0.0000001" style="width: 100%;" v-model:value="domainConfig.dazm" />
              </a-form-item>
              <a-form-item label="感知范围半径（m）">
                <a-input v-model:value="domainConfig.radius" />
              </a-form-item>
              <a-form-item label="感知范围集合ID">
                <a-input disabled v-model:value="domainConfig.fldid" />
              </a-form-item>
              <a-form-item label="调制指纹ID">
                <a-input disabled v-model:value="domainConfig.modsig" />
              </a-form-item>
              <a-form-item style="text-align: right;">
                <a-button type="primary" @click="decoratorVis = !decoratorVis">高级设置</a-button>
              </a-form-item>
              <div v-if="decoratorVis">
                <a-form-item label="感知范围高度差模型">
                  <a-select v-model:value="domainConfig.wave_hgtdiff_model">
                    <a-select-option :value="1">海拔大于0以上目标域感知范围干涉</a-select-option>
                    <a-select-option :value="0">不区分海拔高于0还是低于0，全部干涉</a-select-option>
                    <a-select-option :value="-1">海拔小于0以下目标感知范围干涉</a-select-option>
                  </a-select>
                </a-form-item>
                <a-form-item label="感知范围高度差函数参数1">
                  <a-input v-model:value="domainConfig.wave_hgtdiff_param1" />
                </a-form-item>
                <a-form-item label="感知范围高度差函数参数2">
                  <a-input v-model:value="domainConfig.wave_hgtdiff_param2" />
                </a-form-item>
                <a-form-item label="epsln">
                  <a-input v-model:value="domainConfig.epsln" />
                </a-form-item>
                <a-form-item label="多少毫秒内停止感知（ms）">
                  <a-input v-model:value="domainConfig.stopSensingIn" />
                </a-form-item>
                <a-form-item label="感知范围可复制最大数量">
                  <a-input v-model:value="domainConfig.multiplier" />
                </a-form-item>
                <a-form-item label="功率（W）">
                  <a-input v-model:value="domainConfig.pwr_watts" />
                </a-form-item>
                <a-form-item label="传播模型">
                  <a-select v-model:value="domainConfig.ppgt_mdl" show-search allowClear placeholder="请选择传播模型"
                    :options="ppgtOptions" @focus="ppgtFocus" />
                </a-form-item>
                <a-form-item label="增益图">
                  <a-select v-model:value="domainConfig.gaingraph" show-search allowClear placeholder="请选择增益图"
                    :options="gaingraphOptions" @focus="gaingraphFocus" />
                </a-form-item>
              </div>
            </a-form>
          </a-tab-pane>
          <a-tab-pane key="2" tab="物理配置">
            <physicsConfig :domainConfig="domainConfig"></physicsConfig>
          </a-tab-pane>
        </a-tabs>
      </div>
      <!-- 任务路径表单 -->
      <a-tabs v-if="isOODAofAxns == 6">
        <a-tab-pane key="1" tab="通用参数">
          <a-form :model="wayPonintsDataConfig" ref="waypointsRef" :rules="wayPonintsDataConfigRules"
            style="margin-top: 20px;" :label-col="{ style: { width: '170px', } }" name="basic" autocomplete="off">
            <a-form-item label="任务路径key">
              <a-input disabled v-model:value="wayPonintsDataConfig.wpsKey" />
            </a-form-item>

            <a-form-item name="wpsKeyword" label="任务路径点关键字">
              <a-input @input="validatewpsKeyword()" v-model:value="wayPonintsDataConfig.wpsKeyword" />
            </a-form-item>
            <a-form-item label="任务路径来源AgentId">
              <a-input disabled v-model:value="wayPonintsDataConfig.wpsSourceAgentId" />
            </a-form-item>
            <a-form-item>
              <a-button type="primary" @click="wayPonintVis = !wayPonintVis">高级设置</a-button>
            </a-form-item>
            <div v-if="wayPonintVis">
              <a-form-item label="任务路径点序列用途">
                <a-input v-model:value="wayPonintsDataConfig.wpsUsage" />
              </a-form-item>
              <a-form-item label="生成任务路径消耗的时间">
                <a-input v-model:value="wayPonintsDataConfig.wpsGenTimeConsumed" />
              </a-form-item>
              <a-form-item label="任务路径点坐标参考">
                <a-select v-model:value="wayPonintsDataConfig.wpsFrame" style="width: 120px">
                  <a-select-option :value="0">经纬度数据</a-select-option>
                  <a-select-option :value="1">笛卡尔坐标数据</a-select-option>
                </a-select>
              </a-form-item>
            </div>
          </a-form>
        </a-tab-pane>
        <a-tab-pane key="2" tab="路径点设置">
          <a-table :columns="wayPointClounms" :data-source="wayPonintsDataConfig.wps" class="table" :pagination="false">
            <template v-slot:bodyCell="{ column, record, index }">
              <template v-if="column.key === 'referenceHei'">
                <a-select @change="changeWayPointLine(4, record.pointReferenceHei, index)"
                  v-model:value="record.pointReferenceHei" style="width: 120px">
                  <a-select-option :value="0">参考海面</a-select-option>
                  <a-select-option :value="1">参考地面</a-select-option>
                </a-select>
              </template>

              <template v-else-if="column.key === 'latitude'">
                <a-input @blur="changeWayPointLine(2, record.latitude, index)" v-model:value="record.latitude" />
              </template>

              <template v-else-if="column.key === 'height'">
                <a-input @blur="changeWayPointLine(3, record.height, index)" v-model:value="record.height" />
              </template>

              <template v-else-if="column.key === 'longitude'">
                <a-input @blur="changeWayPointLine(1, record.longitude, index)" v-model:value="record.longitude" />
              </template>

              <template v-else-if="column.key === 'operation'">
                <a-button type="link" danger
                  @click="delPointLine(wayPonintsDataConfig.wps, record, index)">删除</a-button>
              </template>

              <!-- <template v-else-if="column.key === 'number'">
                  <a-input @blur="changeWayPointLine(1,record.number,index)" v-model:value="record.longitude" />
                </template> -->
            </template>
          </a-table>
          <div style="text-align:center;padding:20px 0;position:relative">
            <a-button @click="clearDraw" style="margin-right:20px;"
              v-if="wayPonintsDataConfig.isShowClear">清除绘制</a-button>
            <a-button type="primary" @click="drawLine" :disabled="wayPonintsDataConfig.isShowClear"
              style="margin-right:20px;">绘制任务路径</a-button>
            <!-- <a-button type="primary" @click="drawPoint(1)" :disabled="wayPonintsDataConfig.isShowClear"
              style="margin-right:20px;">绘制不动点</a-button> -->
          </div>
        </a-tab-pane>
        <a-tab-pane key="3" tab="路径生成">
          <a-form :model="wayPonintsDataConfig" :rules="wayPonintsDataConfigRules" style="margin-top: 20px;"
            :label-col="{ style: { width: '150px', } }" name="basic" autocomplete="off">
            <a-form-item label="约束POIs">
              <a-input v-model:value="wayPonintsDataConfig.wpsGenPOIs" />
            </a-form-item>
            <a-form-item label="约束围栏">
              <a-input v-model:value="wayPonintsDataConfig.wpsGenFences" />
            </a-form-item>
            <a-form-item label="路径生成器">
              <!-- <a-input v-model:value="wayPonintsDataConfig.wpsPathPlanner" /> -->
              <a-select v-model:value="wayPonintsDataConfig.wpsPathPlanner" show-search allowClear
                placeholder="请选择路径生成器" :options="pathOptions" @focus="pathFocus"
                @change="wayPonintsChange(wayPonintsDataConfig.wpsPathPlanner, wayPonintsDataConfig)" />
            </a-form-item>
            <a-form-item label="路径生成配置">
              <Codemirror ref="cm1" @codeValue="codeValuewayPonintsSettings" :place="'请输入json配置'"
                :codeM="wayPonintsDataConfig.wpsPathPlannerSettings" :SettingsContent="false"></Codemirror>
            </a-form-item>
          </a-form>
        </a-tab-pane>
        <a-tab-pane tab="自然语言描述">
          <a-form :model="wayPonintsDataConfig" :rules="wayPonintsDataConfigRules" style="margin-top: 20px;"
            :label-col="{ style: { width: '170px', } }">
            <a-form-item label="任务路径点自然语言描述">
              <a-input v-model:value="wayPonintsDataConfig.wpsTalk" />
            </a-form-item>
          </a-form>
        </a-tab-pane>
      </a-tabs>
      <!-- 兴趣点POI -->
      <a-tabs v-if="isOODAofAxns == 8">
        <a-tab-pane key="1" tab="通用参数">
          <!-- 新增POI时的表单 -->
          <a-form :model="pois" :label-col="{ style: { width: '180px', } }" :rules="poisRule" name="basic"
            autocomplete="off">
            <a-form-item>
              <template #label>
                <span style="color: red;">*</span>
                <span>{{ $t('message.poiKey') }}</span>
              </template>
              <a-input disabled v-model:value="pois.poiKey" />
            </a-form-item>
            <a-form-item name="poiKeyword" :label="$t('message.poiKeyWord')">
              <a-input :placeholder="$t('message.pleaseEnter') + $t('message.poiKeyWord')"
                v-model:value="pois.poiKeyword" @input="validatePOIKeyWord()" />
            </a-form-item>
            <a-form-item name="poiName" :label="$t('message.poiName')">
              <a-input :placeholder="$t('message.pleaseEnter') + $t('message.poiName')"
                @blur="formNameChangeTreeName(pois.poiName)" v-model:value="pois.poiName" />
            </a-form-item>
            <a-form-item name="poiNameI18n" :label="$t('message.poiNameI18n')">
              <a-input :placeholder="$t('message.pleaseEnter') + $t('message.poiNameI18n')" v-model:value="pois.poiName"
                @blur="formNameChangeTreeName(pois.poiName)" />
            </a-form-item>
            <a-form-item :label="$t('message.poiFrame')">
              <a-select ref="select" v-model:value="pois.poiFrame" style="width: 300px">
                <a-select-option :value="1">{{ $t('message.relativeCoordinate') + '(相对于实体中心点的坐标)' }}</a-select-option>
                <a-select-option :value="0">{{ $t('message.absoluteCoordinate') + '(经纬度高)' }}</a-select-option>
              </a-select>
            </a-form-item>
            <a-form-item :label="$t('message.poiLabels')">
              <a-input v-model:value="pois.poiLabels"
                :placeholder="$t('message.pleaseEnter') + $t('message.poiLabels')" />
              <!-- <a-select v-model:value="pois.poiLabels" mode="multiple"
                :placeholder="$t('message.pleaseEnter') + $t('message.poiLabels')" :options="poiLabelsOptions"
                @change="handleChange"></a-select> -->
            </a-form-item>
            <a-form-item label="是否为向量：">
              <a-switch @change="changeDirection" v-model:checked="pois.isPoiDirection" />
            </a-form-item>
            <a-form-item v-if="pois.isPoiDirection" :label="$t('message.poiDirection')">
              <a-input-number :placeholder="$t('message.pleaseEnter') + $t('message.poiDirection')"
                @change="isDirection" style="width:100%;" v-model:value="pois.poiDirection" :min="-1" :max="360" />
            </a-form-item>
            <a-form-item>
              <template #label>
                <span v-if="pois.poiFrame == 1">X</span>
                <span v-else>{{ $t('message.longitude') }}</span>
                <span v-if="pois && pois.longitude !== undefined">{{ pois.longitude >= 0 ? '(°E)' : '(°W)' }}</span>
              </template>
              <a-input-number v-model:value="pois.longitude" @blur="changeWayPointLine(1)" style="width: 100%"
                :min="-180" :max="180" />
            </a-form-item>
            <a-form-item>
              <template #label>
                <span v-if="pois.poiFrame == 1">Y</span>
                <span v-else>{{ $t('message.latitude') }}</span>
                <span v-if="pois && pois.latitude !== undefined">{{ pois.latitude >= 0 ? '(°N)' : '(°S)' }}</span>
              </template>
              <a-input-number v-model:value="pois.latitude" @blur="changeWayPointLine(1)" style="width: 100%" :min="-90"
                :max="90" />
            </a-form-item>
            <a-form-item>
              <template #label>
                <span v-if="pois.poiFrame == 1">Z</span>
                <span v-else>{{ $t('message.height') }}</span>
                <span v-if="pois && pois.height">(m)</span>
              </template>
              <a-input-number v-model:value="pois.height" @blur="changeWayPointLine(1)" style="width: 100%" />
            </a-form-item>
            <div v-if="isCheckPolygenPoint">
              <a-form-item label="选中点经度">
                <a-input @blur="changeWayPointLine(1)" v-model:value="pois.pointLon" />
              </a-form-item>
              <a-form-item label="选中点维度">
                <a-input @blur="changeWayPointLine(2)" v-model:value="pois.pointLat" />
              </a-form-item>
              <a-form-item label="选中点高度">
                <a-input @blur="changeWayPointLine(3)" v-model:value="pois.pointHei" />
              </a-form-item>
            </div>
            <div style="text-align:center;padding-bottom:20px;">
              <a-button @click="clearDraw" style="margin-right:20px;" v-if="pois.isShowClearPOI">清除绘制</a-button>
              <a-button type="primary" @click="drawPoint" v-if="pois.poiDirection < 0"
                :disabled="pois.isShowClearPOI">绘制POI点</a-button>
              <a-button type="primary" @click="drawPoiArrow" v-else-if="pois.poiDirection >= 0"
                :disabled="pois.isShowClearPOI">绘制POI</a-button>
            </div>
          </a-form>
        </a-tab-pane>
        <a-tab-pane key="2" tab="POI参数" force-render>
          <a-button @click="addVardefs(pois.poiVarDefs)" type="primary">添加参数</a-button>
          <div style="border-bottom: 1px solid #f1f1f1;" v-for="(item, index) in pois.poiVarDefs" :key="index">
            <div style="text-align:right;padding-top:10px;">
              <a-popconfirm title="确定要删除吗?" ok-text="确认" cancel-text="取消"
                @confirm="deleteVardefs(pois.poiVarDefs, index)">
                <CloseCircleOutlined style="cursor: pointer;font-size:20px;" />
              </a-popconfirm>
            </div>
            <vardefsVue :vardefsConfig="item" />
          </div>
        </a-tab-pane>
        <a-tab-pane key="3" tab="点或区域">
          <a-upload v-model:file-list="geoJsonList" :showUploadList="false" name="file" accept=".geojson"
            :beforeUpload="uploadgeoJsonBefore">
            <a-button type="primary">
              <upload-outlined></upload-outlined>
              {{ $t('message.upload') }}
            </a-button>
          </a-upload>
          <!-- <a-button v-if='pois.value.poiGeoJSON.features && pois.value.poiGeoJSON.features.length > 0'  style="margin-left:20px;">定位</a-button> -->
          <a-button v-if='pois.poiGeoJSON.features && pois.poiGeoJSON.features.length > 0'
            @click="cliReomoveGeoJsonData" danger style="margin-left:20px;">清除</a-button>
          <div v-if='pois.poiGeoJSON.features && pois.poiGeoJSON.features.length > 0'>
            <a-row style="margin-top: 20px;"
              v-for="(item, index) in pois.poiGeoJSON.features[0].geometry.coordinates[0]" :key="index" :gutter="10">
              <a-col :span="8">
                <a-input-number style="width:100%;" v-model:value="item[0]" />
              </a-col>
              <a-col :span="8">
                <a-input-number style="width:100%;" v-model:value="item[1]" />
              </a-col>
              <a-col :span="8">
                <a-input-number style="width:100%;" v-model:value="item[2]" />
              </a-col>
            </a-row>
          </div>
        </a-tab-pane>
      </a-tabs>
      <!-- 子实体表单 -->
      <div v-if="isOODAofAxns == 10">
        <subagentsPage @formNameChangeTreeName="formNameChangeTreeName" @getChildAgentModelUrl="getChildAgentModelUrl"
          @changeChildAgentVol="changeChildAgentVol" :subagentsData="subagents" />
      </div>
      <!-- 子实体下的offset表单 -->
      <div v-if="isOODAofAxns == 11">
        <subagentsOffset @changeSonEntityPosition="changeSonEntityPosition"
          @formNameChangeTreeName="formNameChangeTreeName" :childVolumeOffsets="childVolumeOffsetsConfig" />
      </div>
      <!-- 子实体下的offset表单 -->
      <div v-if="isOODAofAxns == 12">
        <multipleCheckEntity v-if="multipleType == 1" ref="multipleCheck" :scene="scene"
          :agentConfigArray="agentConfigArray" :alignEntityForm="alignEntityForm"></multipleCheckEntity>
        <multipleEntityYawRoll v-if="multipleType == 2" ref="multipleCheckYaw" :scene="scene"
          :agentConfigArray="agentConfigArray" :alignEntityForm="alignEntityForm"></multipleEntityYawRoll>
      </div>
      <template #extra>
        <a-space v-if="statusType == 'update'">
          <a-button style="margin-right: 20px;" @click="closeDrawer">取消</a-button>
          <!-- <a-button type="primary" v-if="isOODAofAxns == 10 || isOODAofAxns == 11" @click="clickSaveSubAgent" html-type="submit">保存</a-button> -->
          <!-- 保存POI -->
          <a-button type="primary" v-if="isOODAofAxns == 8" @click="savePOIs" html-type="submit">保存</a-button>
          <!-- 保存行为树 -->
          <!-- <a-button type="primary" v-else-if="isOODAofAxns == 13" @click="savetree" html-type="submit">保存</a-button> -->
          <!-- 保存条令 -->
          <!-- <a-button type="primary" v-else-if="isOODAofAxns == 14" @click="addDoctrine" html-type="submit">保存</a-button> -->
          <!-- 通信协议栈保存 -->
          <a-button type="primary" v-else-if="isOODAofAxns == 15" @click="saveProtocol" html-type="submit">保存</a-button>
          <!-- 认知模型 -->
          <!-- <a-button type="primary" v-else-if="isOODAofAxns == 16" @click="saveCognitiveModel"
            html-type="submit">保存</a-button> -->
          <!-- 总体保存 -->
          <a-button type="primary" v-else-if="isOODAofAxns != 12" @click="saveComData" html-type="submit"
            :disabled=overSave>保存</a-button>
        </a-space>
      </template>
    </a-drawer>
    <!-- 新增动力学选择类型 -->
    <a-modal v-model:visible="showAddDynamics" :maskClosable="false" :keyboard="false" :closable="false"
      title="选择动力学类型">
      <a-form-item label="动力学类型：">
        <a-select v-model:value="addDynamicsType">
          <a-select-option value="taskDynamics">任务动力学</a-select-option>
          <a-select-option value="positionDynamics">位置动力学</a-select-option>
          <a-select-option value="guidanceDynamics">制导动力学</a-select-option>
          <a-select-option value="rojectileDynamics">抛体动力学</a-select-option>
        </a-select>
      </a-form-item>
      <template v-if="statusType == 'update'" #footer>
        <a-button key="back" @click="handleCancelModal">{{ $t('message.cancel') }}</a-button>
        <a-button key="submit" type="primary" @click="handleAddDynamic">{{ $t('message.ok') }}</a-button>
      </template>
    </a-modal>
    <!-- 新增感知组件 -->
    <a-modal v-model:visible="showAddPerception" :maskClosable="false" :keyboard="false" :closable="false"
      title="选择感知组件">
      <a-form-item>
          <template #label>
              <span style="color: red;">*</span>
              <span>创建人筛选</span>
          </template>
          <a-radio-group v-model:value="createFilterValue" @change="changeFilter" name="radioGroup">
              <a-radio value="1">筛选自己</a-radio>
              <a-radio value="2">筛选所有</a-radio>
          </a-radio-group>
      </a-form-item>
      <a-form-item >
        <template #label>
          <span style="color:red;">*</span>
          <span>感知组件</span>
        </template>
        <a-select placeholder="请选择感知组件" v-model:value="perceptionModalValue">
          <a-select-option v-for="item in perceptionList" :key="item.agentKey" :value="item.agentKey">{{ item.agentName + '(' + item.agentNameI18n + ')' }}</a-select-option>
        </a-select>
      </a-form-item>
      <div style="font-size: 12px;color: #999;">
        添加感知域请选中感知范围根节点后从底部拖拽
      </div>
      <template v-if="statusType == 'update'" #footer>
        <a-button key="back" @click="handleClsePerceptionModal">{{ $t('message.cancel') }}</a-button>
        <a-button key="submit" type="primary" @click="handleAddPerception">{{ $t('message.ok') }}</a-button>
      </template>
    </a-modal>
    <!-- 行为树 -->
    <treeBehavior v-if="isOODAofAxns == 13" :isOODAofAxns="isOODAofAxns" :treeConfig="treeConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- 条令 -->
    <doctrineForm v-if="isOODAofAxns == 14" :axnList="filteredAxnList" :campId="agentConfig.agentCamp"
      :subagentsData="agentConfigArray[0].children[0].children" :agentJetdsCodes="agentConfig.agentJetdsCodes"
      :doctrineFormData="doctrineFormData" :isOODAofAxns="isOODAofAxns" @closeDrawerForm="closeDrawer"
      @saveMenu="saveMenu">
    </doctrineForm>
    <!-- 动作指令 -->
    <actionCommand v-if="isOODAofAxns == 1" :isOODAofAxns="isOODAofAxns" :agentAxnsConfig="agentAxnsConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- ooda -->
    <BehaviorOODA v-if="isOODAofAxns == 2" :isOODAofAxns="isOODAofAxns" :oodaConfig="oodaConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- 参数配置 -->
    <vardefsSave v-if="isOODAofAxns == 7" :isOODAofAxns="isOODAofAxns" :vardefsData="vardefsConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- 认知模型 -->
    <CognitiveModel v-if="isOODAofAxns == 16" :isOODAofAxns="isOODAofAxns" @closeDrawerForm="closeDrawer"
      @saveMenu="saveMenu" :cognitiveConfig="cognitiveConfig" />
    <!-- 时空标注 -->
    <SpaceTimeAnnotation v-if="isOODAofAxns == 17" :isOODAofAxns="isOODAofAxns" :tsmarksConfig="tsmarksConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- 动力学表单 -->
    <dynamicsDrawerForm v-if="(isOODAofAxns == 9 || isOODAofAxns == 18)" :isOODAofAxns="isOODAofAxns"
      @dynamicSubmit="dynamicSubmit" @closeDrawerForm="closeDrawer" :selectedKeys="selectedKeys"
      :agentTreeData="agentConfigArray[0].children[2]" :agentConfig="agentConfig" />
  </div>
  <!-- 评估指标 -->
  <evaluationIndicators v-if="isOODAofAxns == 19" :isOODAofAxns="isOODAofAxns" :evalIndexesConfig="evalIndexesConfig"
    @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
</template>

<script setup>
import { ref, onMounted, computed, reactive, watch, toRefs, createVNode, nextTick, watchEffect, onUnmounted } from 'vue';
import * as THREE from 'three';
import { GLTFLoader } from "three/examples/jsm/loaders/GLTFLoader"//gltf/glb模型加载
import { DRACOLoader } from 'three/examples/jsm/loaders/DRACOLoader';  //解压缩
import { FontLoader } from 'three/examples/jsm/loaders/FontLoader';
import { TextGeometry } from 'three/examples/jsm/geometries/TextGeometry';
import { OBJLoader } from 'three/addons/loaders/OBJLoader.js';
import { FBXLoader } from 'three/examples/jsm/loaders/FBXLoader.js';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls';//控制器
import { DragControls } from "three/examples/jsm/controls/DragControls"; //拖拽控件
import { TransformControls } from "three/examples/jsm/controls/TransformControls"; //可视化平移控件
import { TrackballControls } from 'three/examples/jsm/controls/TrackballControls'; //轨迹球
import { CanvasTexture, SpriteMaterial, Sprite } from 'three';
// import { gizmo } from "three-gizmo";
import deepCopy from '/public/js/deepCopy.js';//深拷贝
import axios from 'axios'
import { message, Modal } from 'ant-design-vue';
import { PlusOutlined, DownOutlined, ExclamationCircleOutlined, MinusOutlined, CloseCircleOutlined, CloseOutlined, uploadOutlined, InfoCircleTwoTone, LoadingOutlined } from '@ant-design/icons-vue';
import { useRouter, useRoute } from 'vue-router';
import {
  getAllEval, getTimeSpaceMark, deleteTimeSpaceMark, deleteAction, getAllDoctrine, getAction, getAllOODAData, deleteOODAData, deleteWps, deleteEval,getAllSmdComponent,
  getCampByCampId, deleteCommStackById, saveCommStackConfig, getAllCommStack, deleteCommStack, updateCommStack, saveCommStack, getBehaviorTree, deleteDoctrine,saveScForAgent,
  updateBehaviorTree, deleteBehaviorTree, getAgentById, editAgentsData, deleteAgentPOIs, saveDoctrine, saveSubAgent, updateAction, saveAction, saveVariable, updateVariable, getAllVariable, deleteVariable,
  updatePoi, savePoi, selectAllModel, getIconTypeList, getAllCamp, getPluginByType, updateDoctrine, getAllCognitive, saveCognitive, updateCognitive, deleteCognitive
} from '../../utils/api.js'
import Codemirror from "./codeMIrror.vue";//代码编辑框组件
import addWaypoints from './addWaypoints.vue';//任务路径点表单组件
import vardefsSave from './vardefsSave.vue';//参数表单
import vardefsVue from './vardefs.vue';//参数表单
import agentJetds from './agentJetds.vue';//选择装备分类
import domainForm from './domainForm.vue';//感知范围
import doctrineForm from './doctrineForm.vue';//条令
import treeBtndsVue from './treeBtnds.vue';//行为树表单
import subagentsPage from './subagentsPage.vue';//子实体表单组件
import dynamicsDrawerForm from './dynamicsDrawerForm.vue';//子实体表单组件
import subagentsOffset from './subagentsOffset.vue';//子实体下偏移量的表单
import multipleCheckEntity from './multipleCheckEntity.vue';//子实体下的偏移量多选时的表单
import multipleEntityYawRoll from './multipleEntityYawRoll.vue';//子实体下的偏移量多选时的表单
import protocolStack from './protocolStack.vue';//协议栈
import CognitiveModel from './CognitiveModel.vue' //认知模型
import BehaviorOODA from './BehaviorOODA.vue' //ooda
import physicsConfig from './physicsConfig.vue' //物理配置
import SpaceTimeAnnotation from './spaceTimeAnnotation.vue';//时空标注
import evaluationIndicators from './evaluationIndicators.vue';//评估指标
import actionCommand from './actionCommand.vue'
import treeBehavior from './treeBehavior.vue' //行为树
import { useI18n } from "vue-i18n";
import axiosInstance from '../../utils/http';
const statusType = ref('update')

let createFilterValue = ref('1')
const baseURL = axiosInstance.defaults.baseURL;
const { t } = useI18n();
const route = useRoute()
const router = useRouter()
const cm = ref(null)
const cm1 = ref(null)

let configTitle = ref('Agent配置')
let wayPRef = ref(null)
let multipleCheck = ref(null)
let multipleCheckYaw = ref(null)
let helperGizmo
const container = ref(null);
let multipleType = ref(1)
const draggableDiv = ref(null);
const showDraggable = ref(false);
let cognitiveConfig = ref([])
//感知范围
let domainRules = {
  sensorCorePlugin: [
    {
      required: true,
      message: t('message.pleaseChoose') + '插件名称',
      trigger: 'change',
    },
  ],
  phyconf: [
    {
      required: true,
      message: t('message.pleaseChoose') + '物理配置',
      trigger: 'change',
    },
  ],
  mode: [
    {
      required: true,
      message: t('message.pleaseChoose') + '初始工作模式',
      trigger: 'change',
    },
  ],
}
//显示新增选择动力学类型的弹窗
let showAddDynamics = ref(false);
//选择的添加的动力学类型
let addDynamicsType = ref('');

//agentRules
let agentRules = {
  agentKeyword: [
    {
      required: true,
      message: t('message.pleaseEnter') + t('message.agentKeyword'),
      trigger: 'blur',
    },
  ],
  agentName: [
    {
      required: true,
      message: t('message.pleaseEnter') + t('message.agentName'),
      trigger: 'blur',
    },
  ],
  // agentNameI18n: [
  //   {
  //     required: true,
  //     message: t('message.pleaseEnter') + t('message.agentNameI18n'),
  //     trigger: 'blur',
  //   },
  // ],
  agentCamp: [
    {
      required: true,
      message: t('message.pleaseEnter') + t('message.agentCamp'),
      trigger: 'change',
    }
  ],
  modelUrlSlim: [
    {
      required: true,
      message: t('message.pleaseEnter') + t('message.modelUrlSlim'),
      trigger: 'change',
    }
  ],
}

//兴趣点poi
let poisRule = {
  poiKeyword: [
    {
      required: true,
      message: t('message.pleaseEnter') + t('message.poiKeyWord'),
      trigger: 'blur',
    },
  ],
  poiNameI18n: [{
    required: true,
    message: t('message.pleaseEnter') + t('message.poiNameI18n'),
    trigger: 'blur',
  }],
  poiName: [{
    required: true,
    message: t('message.pleaseEnter') + t('message.poiName'),
    trigger: 'blur',
  }],
}

//感知范围集合rules
let fldmRules = {
  fldmdName: [{
    required: true,
    message: t('message.pleaseEnter') + t('message.fldmd') + t('message.serverName'),
    trigger: 'blur',
  }],
  fldmdNameI18n: [{
    required: true,
    message: t('message.pleaseEnter') + t('message.International'),
    trigger: 'blur',
  }],
  fldmdkwd: [{
    required: true,
    message: t('message.pleaseEnter') + t('message.fldmd') + t('message.vardefsKeyWord'),
    trigger: 'blur',
  }],
}
//任务路径
let wayPonintsDataConfigRules = {
  wpsKeyword: [{
    required: true,
    message: t('message.pleaseEnter') + '任务路径点关键字',
    trigger: 'blur',
  }],
}
let waypointsRef = ref(null)
//行为树
let treeConfigRules = {
  btName: [{
    required: true,
    message: t('message.pleaseEnter') + '行为树名称',
    trigger: 'blur',
  }],
  btNameI18n: [{
    required: true,
    message: t('message.pleaseEnter') + '行为树名称',
    trigger: 'blur',
  }],
}
const selectedModelIndex = ref(null); // 存储选中的模型索引
const canvas = ref(null)
let model //主模型
let selectedModel
let dataNameShow = ref('')
let geoJsonList = ref([]);//上传的geoGjson文件list
const generateUniqueId = (prefix = '') => {
  const timestamp = new Date().getTime();
  const randomId = Math.random().toString(36).slice(2);
  return prefix + timestamp + randomId;
}
let collapseActive = ref(1)
let isCheckPolygenPoint = ref(false)
let checkLinePointIndex = ref(null)
let AgentModelUrl = ref('')
let draggeControl
let isOODAofAxns = ref(0)
let resetCodeMirror = ref(true);
let initPosition = ref([113.262993525957, 23.376968549577436, 5000])
const sonModelList = ref([
  {
    key: '3',
    name: '感知范围',
    link: '',
    data: {
      fldmdkey: '',//agent键
      fldmdName: "感知范围",//实体名称
      fldmdNameI18n: "radar",//实体名称i18n
      fldmdkwd: "",//标识符名称
      agentkeyword: "",//标识符名称
      i18nLabels: [{
        uuid: "752B07DC-1578-7DD6-D759-F5DB87D10A04",
        transtgt: "fldmdNameI18n"
      }],
      offsetx: 1.0,
      offsety: 1.0,
      offsetz: 1.0,
      orient: 0,
      passive: true,
      smds: [{
        mode: 0,
        phyconf: 1,
        pitch: 0,
        sensorCorePlugin: null,
        sensorCorePluginSettings: "",
        wave_hgtdiff_model: 0,
        azimuth: 0,
        wave_hgtdiff_param1: 0,
        wave_hgtdiff_param2: 0,
        dpch: 155,
        dazm: 120,
        epsln: 0.00001,
        emgwpty: 0,
        sndwpty: 0,
        radius: 1,
        frqmean: 1000,
        frqvarn: 20,
        pwr_watts: 0,
        ppgt_mdl: 0,
        gaingraph: 0,
        frqdist: null,
        frqdistcfg: "",
        wavescale: 0,
        frqusage: 1,
        wavesndrcv: 0,
        silencegap: 200,
        fldid: '',
        modsig: '',
        stopSensingIn: 5000,
        multiplier: 1
      }]
    },
    type: 2,
  },
]);
const isShowLabels = ref(true);//是否显示地图子组件的显示隐藏标注按钮
const drawList = ref([{
  name: '绘制点',
  type: 'point'
}])
let centerCom
let renderer, camera, scene, controls, mixer, loader;
const raycaster = new THREE.Raycaster();
let selectedObject = null;
let intersects = [];
let selectcampList = ref([])
const circleCombinations = ref([])
//树形结构
let agentConfigArray = reactive([
  {
    title: 'Untitled Agent',
    key: '',
    formDataNode: {},
    // selectable:false,
    children: [{
      title: t('message.ChildEntities'),
      key: '1-1',
      type: '1',
      slots: {
        icon: 'subagentsIcon',
      },
      hidden: false,
      children: [],
    },
    {
      title: t('message.FormalModel'),
      type: '2',
      key: '2-1',
      slots: {
        icon: 'abstmodelIcon',
      },
      disabled: true,
      children: [],
    },
    {
      title: t('message.dynamics'),
      key: '3-1',
      type: '3',
      slots: {
        icon: 'dynamicsIcon',
      },
      hidden: false,
      children: [],
    }, {
      title: t('message.fieldPerceptual'),
      type: '4',
      key: '4-1',
      slots: {
        icon: 'radarIcon',
      },
      hidden: false,
      children: [],
    }, {
      title: t('message.protocolStack'),
      type: '13',
      key: '13-1',
      slots: {
        icon: 'Commstack',
      },
      hidden: false,
      children: [],
    }, {
      title: t('message.TaskPath'),
      type: '5',
      key: '5-1',
      slots: {
        icon: 'missionPathIcon',
      },
      hidden: false,
      children: [],
    }, {
      title: t('message.PointsOfInterest'),
      type: '6',
      key: '6-1',
      slots: {
        icon: 'poiIcon',
      },
      hidden: false,
      children: [],
    },
    {
      title: t('message.SpaceTimeAnnotation'),
      type: '15',
      key: '15-1',
      slots: {
        icon: 'poiIcon',
      },
      hidden: false,
      children: [],
    },
    {
      title: t('message.constraint') + t('message.Fence'),
      type: '7',
      key: '7-1',
      slots: {
        icon: 'fencesIcon',
      },
      disabled: true,
      children: [],
    },
    {
      title: t('message.parameter') + ' ' + t('message.definition'),
      type: '8',
      key: '8-1',
      slots: {
        icon: 'vardefsIcon',
      },
      hidden: false,
      children: [],
    }, {
      title: t('message.Actioninstructions'),
      type: '9',
      slots: {
        icon: 'axnIcon',
      },
      hidden: false,
      key: '9-1',
      children: [],
    }, {
      title: t('message.BehaviorOODA'),
      type: '10',
      key: '10-1',
      slots: {
        icon: 'oodaIcon',
      },
      hidden: false,
      children: [],
    }, {
      title: '行为树',
      type: '11',
      key: '11-1',
      slots: {
        icon: 'treeIcon',
      },
      hidden: false,
      children: [],
    }, {
      title: '条令',
      type: '12',
      key: '12-1',
      slots: {
        icon: 'doctrine',
      },
      hidden: false,
      children: [],
    },
    {
      title: t('message.CognitiveModel'),
      type: '14',
      key: '14-1',
      slots: {
        icon: 'CognitiveModel',
      },
      disabled: false,
      children: [],
    },
    {
      title: t('message.evaluationIndicators'),
      type: '16',
      key: '16-1',
      slots: {
        icon: 'evaluationIndicatorsIcon',
      },
      disabled: false,
      children: [],
    }
    ],
  }
])
let wayPointClounms = [{
  title: '经度',
  dataIndex: 'longitude',
  key: 'longitude'
}, {
  title: '纬度',
  dataIndex: 'latitude',
  key: 'latitude'
}, {
  title: '高度',
  dataIndex: 'height',
  key: 'height'
}, {
  title: '参考高度',
  dataIndex: 'pointReferenceHei',
  key: 'referenceHei',
},
{
  title: '操作',
  dataIndex: 'operation',
  key: 'operation',
},
  // {
  //   title: '序号',
  //   dataIndex: 'number',
  //   key: 'number',
  // },
];
let poiLabelsOptions = reactive([{
  value: 'AirportV1/ParkingSite',
  label: "停机位"
}, {
  value: 'AirportV1/PushOffSite',
  label: "推出位"
}, {
  value: 'AirportV1/StartSite',
  label: "开车位"
}, {
  value: 'AirportV1/RunwayEntrance',
  label: "跑道入口"
}, {
  value: 'AirportV1/RunwayIntersection',
  label: "跑道交叉点"
}, {
  value: 'AirportV1/StopBar',
  label: "停止线"
}, {
  value: 'AirportV1/RunwayExit',
  label: "跑道脱离口"
}, {
  value: 'AirportV1/LandingPoint',
  label: "落地点"
}])

const clicktree = (treeKey, title, event) => {
  console.log(treeKey, title, event)
}

let isAddAgent = ref(false)
let selectedKeys = ref([]) //左侧树形结构树结构选择的key
let expandedKeys = ref([]) //左侧树形结构展开的值
//添加agent需要用到的数据
let addAgent = reactive({})
//动作显示参数
let agentAxnsConfig = reactive({})
let subagents = reactive({
  childVolumeOffsets: []
})
let wayPointsEntityId
let childVolumeOffsetsConfig = reactive({})
let wayPointViewer
//agent参数
let agentConfig = reactive({
  locatableDynamics: [],
  agentCamp: 'NPC',
  agentCampName: '',
  agentJetdsCodes: [],
  freelanceable: false,
  operatable: false,
  locatable: false,
  missionable: false,
  navigatable: false,
})
let isCheckDomain = ref(false)
let selectAxnsKey = ref('')
let oodaConfig = reactive({  //ooda
  scriptId: "",
  scriptLang: 0,
  oodaVersion: 1,
  oodaActivated: true,
  oodaUsageFilter: 1,
  oodaScript: [],
  oodaScriptList: ''
})
let treeConfig = ref({})
let protocolConfig = ref({
  commStacks: {},
  refFrameEnginesSummary: []
})//协议栈

let commStackConfig = ref({})

let domainConfig = ref({})
let flmdsRef = ref(null)
let doctrineFormData = ref({});//条令参数
let pois = ref({})//POI参数
//感知范围集合相关配置
let fldmdsConfig = ref({})
//任务路径配置
let wayPonintsDataConfig = reactive({})
let wayPointsIndex = ref(null)
//存储选择的树节点的key
const selectTreeNodeKey = ref('')
let vardefsConfig = ref({
  varKeyword: "",
  varName: "",
  varNameI18n: "",
  i18nLabels: [
    {
      "uuid": "",
      "transtgt": ""
    }
  ],
  varType: "",
  stdCode: "",
  varUnit: "",
  varSchema: '',
  varDecoratorSettings: '{}',
  varDecorator: '',
  varDefault: [],
  access: ''
})
let tsmarksConfig = ref({  //时空标注
  tsmarkKeyword: "",
  tsmarkGeojson: "",
  tsmarkName: "",
  tsmarkNameI18n: "",
  tsmarkTalk: ""
})
let evalIndexesConfig = ref([]);// 评估指标数据
let modelUrlList = ref([]);//三维模型库选择url的list
let addAgentKey
let selectSubAgentModel
let alignEntityForm = reactive([])
let mapIconTypeList = ref([]);//选择的二维标识列表（军标）；选择三维模型后选择

let loadingThree = ref(true);
let showAddPerception = ref(false);
let perceptionModalValue = ref(null);
let perceptionList = ref([]);

// 计算属性获取到动作指令的列表数据
const filteredAxnList = computed(() => {
  return agentConfigArray[0].children.find(child => child.type == '9');
});

watch(isOODAofAxns, (newOODA, oldOODA) => {
  // 处理 isOODAofAxns 变化
  if (newOODA == 1) {
    isCheckDomain.value = false
    isAddAgent.value = false
    configTitle.value = '动作配置'
  } else if (newOODA == 2) {
    isAddAgent.value = false
    isCheckDomain.value = false
    configTitle.value = '感知行为配置'
  } else if (newOODA == 3) {
    isAddAgent.value = false
    isCheckDomain.value = false
    configTitle.value = 'Agent配置'
  } else if (newOODA == 4) {
    isCheckDomain.value = false
    configTitle.value = '感知范围集合配置'
  } else if (newOODA == 5) {
    isCheckDomain.value = true
    ppgtFocus()
    gaingraphFocus()
    configTitle.value = '感知范围配置'
  } else if (newOODA == 6) {
    isCheckDomain.value = false
    isAddAgent.value = false
    configTitle.value = '任务路径设置'
    nextTick(() => {
      wayPRef.value.loadWayPoint('wayPoint')
    })
    //加载插件列表
    pathFocus()
  } else if (newOODA == 0) {
    isCheckDomain.value = false
    // wayPonintsDataConfig.isCheckLinePoint = false
  } else if (newOODA == 'multiple') {
    configTitle.value = ''
    isCheckDomain.value = false
    // wayPonintsDataConfig.isCheckLinePoint = false
  } else if (newOODA == 7) {
    isCheckDomain.value = false
    isAddAgent.value = false
    configTitle.value = '参数定义配置'
  } else if (newOODA == 8) {
    configTitle.value = '兴趣点（POI）配置'
    isCheckDomain.value = false
    isAddAgent.value = false
    if (!viewers) {
      nextTick(() => {
        wayPRef.value.loadWayPoint('poi')
      })
    }
  } else if (newOODA == 9) {
    configTitle.value = '动力学配置'
    isCheckDomain.value = false
    isAddAgent.value = false
  } else if (newOODA == 10) {
    configTitle.value = '子级实体配置'
    isCheckDomain.value = false
    isAddAgent.value = false
  } else if (newOODA == 11) {
    configTitle.value = '子项配置'
    isCheckDomain.value = false
    isAddAgent.value = false
  } else if (newOODA == 13) {
    configTitle.value = '行为树配置'
    isCheckDomain.value = false
    isAddAgent.value = false
  } else if (newOODA == 14) {
    configTitle.value = '条令配置'
    isCheckDomain.value = false
    isAddAgent.value = false
  } else if (newOODA == 15) {
    configTitle.value = '通信协议栈配置'
    isCheckDomain.value = false
    isAddAgent.value = false
  }
  else if (newOODA == 16) {
    configTitle.value = '认知模型配置'
    isCheckDomain.value = false
    isAddAgent.value = false
  }
  if (newOODA != 8) {
    poiLabels.value = []
  }

  if (newOODA !== 6 && newOODA !== 8 && (oldOODA == 8 || oldOODA == 6)) {
    nextTick(() => {
      THREE.Object3D.DEFAULT_UP = new THREE.Vector3(0, 0, 1);
      initCanvasModal()
    })
  }
  if (newOODA != 11 && selectedKeys.value.length < 2 && selectSubAgentModel) {
    draggeControl.detach(selectSubAgentModel)
    if (selectSubAgentModel) {
      selectSubAgentModel.traverse(function (child) {
        if (child instanceof THREE.Mesh) {
          child.material.color.setHex(0xffffff); // 设置为白色
        }
      });
    }
    selectSubAgentModel = null
  }
});

//函数定义区域
onMounted(() => {
  statusType.value = route.query.status
  getMapIcon()
  EngineFocus()
  getCampList()
  if (route.query.agentKey) {
    addAgentKey = route.query.agentKey
    getModelUrlList()
  }
  getPerceptionList()
});

//页面卸载时
onUnmounted(() => {
  // 清理 Three.js 相关资源
  if (model) {
    if (model.value) {
      scene.remove(model.value);
      model.value.traverse((node) => {
        if (node.isMesh) {
          node.geometry.dispose();
          if (node.material.map) node.material.map.dispose();
          node.material.dispose();
        }
      });
      model.value = null;
    }
  }

  // 清理 DracoLoader 解码器资源（通过 DRACOLoader 的解码器缓存）
  if (dracoLoader) {
    // dracoLoader.releaseDecoderModule() 用来释放 DRACOLoader 使用的解码器模块
    dracoLoader.dispose(); // 通常调用 dispose 清除加载器残留的内存占用
  }

  if (renderer) {
    renderer.dispose();
    renderer.forceContextLoss();
    renderer.context = null;
    renderer.domElement = null;
    renderer = null;
  }

  if (controls) {
    controls.dispose();
    controls = null;
  }

  if (scene) {
    scene = null;
  }

  if (camera) {
    camera = null;
  }

  if (mixer) {
    mixer.stopAllAction();
    mixer = null;
  }
});

const dynamicSubmit = (data) => {
  agentConfigArray[0].children[2].children = data
  saveComData()
}

//点击关闭新增感知组件弹窗
const handleClsePerceptionModal = () => {
  showAddPerception.value = false
  perceptionModalValue.value = null
}

//向该agent中添加感知组件
const handleAddPerception = () => {
  if(perceptionModalValue.value) {
    saveScForAgent({
      agentKey: route.query.agentKey,
      scKey: perceptionModalValue.value
    }).then(res => {
      if (res.code == 200) {
        message.success('添加成功')
        showAddPerception.value = false
        getModelUrlList()
      } else {
        message.error(res.message)
      }
    })
  }else{
    message.error('请选择感知组件')
    return
  }
}

const changeFilter = (value) => {
  perceptionList.value = []
  getPerceptionList()
}

//获取到感知组件list
const getPerceptionList = () => {
  let userName = sessionStorage.getItem('userName')
  getAllSmdComponent({
    pageNum: 1,
    pageSize: 99999,
    createdBy: createFilterValue.value == '1' ? userName : ''
  }).then(res => {
    if (res.code == 200) {
      perceptionList.value = res.data.content
    }else{
      message.error(res.message)  
    }
  })
}

//关闭添加动力学弹窗
const handleCancelModal = () => {
  showAddDynamics.value = false;
}

//弹窗确认添加动力学
const handleAddDynamic = () => {
  // 循环整个树找到key为3-1的节点
  const { node } = findNodeAndParent(agentConfigArray[0].children, '3-1');
  //根据不同的类型添加不同的动力学
  const addDynamicNode = (type, title) => {
    let dynamicNode = node.children.find(item => item.key == type);
    let key = generateUniqueId('dynamics');
    if (!dynamicNode) {
      node.children.push({
        title: title,
        key: type,
        hidden: false,
        children: [{
          title: title + 1,
          key: key,
          dynamics: {},
          hidden: false,
        }],
      });
    } else {
      // 随机生成一个key
      dynamicNode.children.push({
        title: title + (dynamicNode.children.length + 1),
        key: key,
        dynamics: {},
        hidden: false,
      });
    }
    setTimeout(() => {
      expandedKeys.value.push('3-1');
      expandedKeys.value.push(type);
      selectedKeys.value = [key];
    }, 10);
  };
  if (addDynamicsType.value == 'taskDynamics') {
    addDynamicNode('taskDynamics', '任务动力学');
    agentConfig.missionable = true
  } else if (addDynamicsType.value == 'positionDynamics') {
    addDynamicNode('positionDynamics', '位置动力学');
    agentConfig.locatable = true
  } else if (addDynamicsType.value == 'guidanceDynamics') {
    addDynamicNode('guidanceDynamics', '制导动力学');
    agentConfig.navigatable = true
  } else if (addDynamicsType.value == 'rojectileDynamics') {
    addDynamicNode('rojectileDynamics', '抛体动力学');
    agentConfig.freelanceable = true
  }
  isOODAofAxns.value = 18
  showAddDynamics.value = false;
};

//改变物理配置时
const changeEmgwptyOrsndwpty = () => {
  //提示确认重置吗？
  Modal.confirm({
    title: '提示',
    content: '该操作会重置当前选中感知范围中物理配置的数据，是否确认？',
    okText: '确认',
    cancelText: '取消',
    onOk () {
      domainConfig.value.emgwpty = 0
      domainConfig.value.sndwpty = 0
      //重置当前选中感知范围中物理配置的数据
      domainConfig.value.frqdist = null
      domainConfig.value.frqdistcfg = "{}"
      domainConfig.value.frqmean = 0
      domainConfig.value.frqvarn = 0
      domainConfig.value.wavescale = 0
      domainConfig.value.frqusage = 1
      domainConfig.value.wavesndrcv = 0
      domainConfig.value.silencegap = 0
    },
    onCancel () { },
  });

}

//获取到参与方列表
const getCampList = () => {
  getAllCamp().then(res => {
    if (res.code == 200) {
      selectcampList.value = res.data
    }
  })
}

//获取到地图类型list
const getMapIcon = () => {
  getIconTypeList().then(res => {
    if (res.code == 200) {
      mapIconTypeList.value = res.data
    }
  })
}

//点击改变选择的三维模型
const changeModelUrlSlim = () => {
  for (const item of modelUrlList.value) {
    if (item.sig == agentConfig.modelUrlSlim) {
      AgentModelUrl.value = item.modelUrl
      if(item.mapIconUrl) {
        agentConfig.symbolName = item.mapIconUrl.url
      }
      if(item.thumbnail) {
        agentConfig.thumbnail = item.thumbnail.url
      }
      // agentConfig.symbolSeries = item.mapIconType
    }
  }
}

const onSearch = (input) => {
  if (!input) {
    modelUrlList.value = modelAllList.value
  } else {
    modelUrlList.value = modelAllList.value.filter((item) =>
      item.modelName.toLowerCase().includes(input.toLowerCase())
    );
  }

};
let modelAllList = ref([])
//获取到三维模型库的数据
const getModelUrlList = () => {
  selectAllModel({
    pageNum: 1,
    pageSize: 9999,
  }).then(res => {
    if (res.code == 200) {
      modelUrlList.value = res.data.content
      modelAllList.value = res.data.content
      getAgentDetails(route.query.agentKey)
      for (const iterator of modelUrlList.value) {
        if (iterator.dimModelUrls && iterator.dimModelUrls.length > 0) { // 确保 dimModelUrls 存在且不是 null
          for (const item of iterator.dimModelUrls) {
            if (item.selected) {
              iterator.modelUrl = item.url;
              break; // 找到选中的 url 后可以跳出循环
            }
          }
        }
      }
    }
  })
}

//修改感知范围集合的位置
const changeFldmdPosition = (x, y, z) => {
  const object = scene.getObjectByProperty('uuid', fldmdsConfig.value.fieldModel);
  object.position.set(x, y, z);
}

//输入框中改变感知范围的方位张角值
const changeCircleDazm = (newDazm, key) => {
  // 获取 horizontalChild 和 verticalChild
  const { node, parent, index } = findNodeAndParent(agentConfigArray, key);
  if(!scene) {
    return
  }
  const object = scene.getObjectByProperty('uuid', parent.fieldModel);
  if (!object) {
    return
  }
  const childrenWithChildren = object.children.filter(child => child.children.length > 0);
  let horizontalChild = null;
  let verticalChild = null;
  for (let child of childrenWithChildren) {
    horizontalChild = child.children.find(subChild => subChild.name.includes('horizontal'));
    verticalChild = child.children.find(subChild => subChild.name.includes('vertical'));
  }
  const angle = newDazm / 2; // 将方位张角转换为半角度
  const radians = THREE.MathUtils.degToRad(angle); // 将角度转换为弧度

  // 删除先前的扇形
  const sectorGroup = horizontalChild.getObjectByName('sectorHorGroup');
  sectorGroup.remove(...sectorGroup.children);

  // 创建两个角度为一半的扇形
  const geometry1 = new THREE.CircleGeometry(10, 500, -radians, radians);
  const geometry2 = new THREE.CircleGeometry(10, 500, radians, radians);
  const material = new THREE.MeshBasicMaterial({
    color: 0x0D4787,
    opacity: 0.3,
    transparent: true,
    side: THREE.DoubleSide // 设置为双面可见
  });
  const mesh1 = new THREE.Mesh(geometry1, material);
  const mesh2 = new THREE.Mesh(geometry2, material);
  mesh2.rotation.z = -radians;
  // 将两个扇形组合成一个大的扇形
  sectorGroup.add(mesh1, mesh2);
  // // 更新关联的点和线的位置
  const point1 = horizontalChild.getObjectByName('pointHorizontal1');
  const point2 = horizontalChild.getObjectByName('pointHorizontal2');
  const ray1 = point1.userData.line;
  const ray2 = point2.userData.line;


  // 获取 mesh1 的起始角度和结束角度
  const mesh1StartAngle = mesh1.geometry.parameters.thetaStart;
  const mesh1EndAngle = mesh1StartAngle + mesh1.geometry.parameters.thetaLength;

  // 根据新的角度计算点的位置
  const radius = 1; // 半径
  const newX1 = Math.cos(-mesh1StartAngle) * radius;
  const newY1 = Math.sin(-mesh1StartAngle) * radius;
  const newX2 = Math.cos(mesh1EndAngle) * radius;
  const newY2 = Math.sin(mesh1EndAngle) * radius;

  // 更新点的位置
  point1.position.set(newX1, newY1, point1.position.z);
  point2.position.set(newX2, newY2, point2.position.z);

  // 更新射线的位置
  ray1.geometry.dispose(); // 释放原始几何体以避免内存泄漏
  ray2.geometry.dispose();
  ray1.geometry = new THREE.BufferGeometry().setFromPoints([point1.position, new THREE.Vector3(0, 0, 0)]);
  ray2.geometry = new THREE.BufferGeometry().setFromPoints([point2.position, new THREE.Vector3(0, 0, 0)]);
}

//输入框中改变感知范围的俯仰张角
const changeCirclePitch = (newPitch, key) => {
  // 获取 verticalChild
  const { node, parent, index } = findNodeAndParent(agentConfigArray, key);
  if(!scene) {
    return
  }
  const object = scene.getObjectByProperty('uuid', parent.fieldModel);
  if (!object) {
    return
  }
  const childrenWithChildren = object.children.filter(child => child.children.length > 0);
  let verticalChild = null;
  for (let child of childrenWithChildren) {
    verticalChild = child.children.find(subChild => subChild.name.includes('vertical'));
  }

  const angle = newPitch / 2; // 将俯仰角转换为半角度
  const radians = THREE.MathUtils.degToRad(angle); // 将角度转换为弧度
  // 删除先前的扇形
  const sectorGroup = verticalChild.getObjectByName('verGroupSector');
  sectorGroup.remove(...sectorGroup.children);

  // 创建两个角度为一半的扇形
  const geometry1 = new THREE.CircleGeometry(10, 500, -radians, radians);
  const geometry2 = new THREE.CircleGeometry(10, 500, radians, radians);
  const material = new THREE.MeshBasicMaterial({
    color: 0x225723,
    opacity: 0.3,
    transparent: true,
    side: THREE.DoubleSide // 设置为双面可见
  });
  const mesh1 = new THREE.Mesh(geometry1, material);
  mesh1.name = "sector1Ver"
  const mesh2 = new THREE.Mesh(geometry2, material);
  mesh2.name = "sector2Ver"
  mesh2.rotation.z = -radians;
  // 将两个扇形组合成一个大的扇形
  sectorGroup.add(mesh1, mesh2);

  // 更新关联的点和线的位置
  const point1 = verticalChild.getObjectByName('pointVertical1');
  const point2 = verticalChild.getObjectByName('pointVertical2');
  const ray1 = point1.userData.line;
  const ray2 = point2.userData.line;

  // 获取 mesh1 的起始角度和结束角度
  const mesh1StartAngle = mesh1.geometry.parameters.thetaStart;
  const mesh1EndAngle = mesh1StartAngle + mesh1.geometry.parameters.thetaLength;

  // 根据新的角度计算点的位置
  const radius = 1; // 半径
  const newX1 = Math.cos(-mesh1StartAngle) * radius;
  const newZ1 = Math.sin(-mesh1StartAngle) * radius;
  const newX2 = Math.cos(mesh1EndAngle) * radius;
  const newZ2 = Math.sin(mesh1EndAngle) * radius;

  // 更新点的位置
  point1.position.set(newX1, point1.position.y, newZ1);
  point2.position.set(newX2, point2.position.y, newZ2);

  // 更新射线的位置
  ray1.geometry.dispose(); // 释放原始几何体以避免内存泄漏
  ray2.geometry.dispose();
  ray1.geometry = new THREE.BufferGeometry().setFromPoints([point1.position, new THREE.Vector3()]);
  ray2.geometry = new THREE.BufferGeometry().setFromPoints([point2.position, new THREE.Vector3()]);
}


//保存poi点的数据
const savePOIs = () => {
  const poisData = deepCopy(pois.value)
  if (poisData.poiPoint.length == 0 && !poisData.poiGeoJSON.features) {
    message.error('请设置poi兴趣点的位置！')
    return
  }
  if (poisData.poiName == '') {
    message.error('请填写poi名称！')
    return
  }
  poisData.poiKeyword = poisData.poiName
  poisData.poiNameI18n = poisData.poiName
  delete poisData.wayPointsEntityId
  for (const poiV of poisData.poiVarDefs) {
    if (poiV.varSchema == '') {
      poiV.varSchema = {}
    } else {
      poiV.varSchema = JSON.parse(poiV.varSchema)
    }
    if (!poiV.varDecoratorSettings) {
      poiV.varDecoratorSettings = {}
    } else {
      poiV.varDecoratorSettings = JSON.parse(poiV.varDecoratorSettings)
    }
  }
  if (poisData.poiGeoJSON.features) {
    if (poisData.poiGeoJSON.features.length > 0) {
      poisData.poiGeoJSON.features[0].geometry.coordinates.push(poisData.poiGeoJSON.features[0].geometry.coordinates[0])
    }
  }
  poisData.agentKey = addAgentKey
  poisData.poiPoint = [poisData.longitude, poisData.latitude, poisData.height]
  //判断poiLabels是否是数组
  if (!Array.isArray(poisData.poiLabels)) {
    //如果不是数组，转换成数组
    poisData.poiLabels = [poisData.poiLabels]
  }

  if (poisData.poiKey == '') {
    delete poisData.poiKey
    savePoi(poisData).then(res => {
      if (res.code == 200) {
        message.success('添加POI成功！')
      } else {
        if (res.data.errors) {
          const resultString = res.data.errors
            .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
            .join('\n'); // 每个对象的字符串用换行符分隔

          message.error(resultString)
        } else {
          message.error(res.message)
        }
      }
    })
  } else {
    updatePoi(poisData).then(res => {
      if (res.code == 200) {
        message.success('修改POI成功！')
      } else {
        if (res.data.errors) {
          const resultString = res.data.errors
            .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
            .join('\n'); // 每个对象的字符串用换行符分隔

          message.error(resultString)
        } else {
          message.error(res.message)
        }
      }
    })
  }
}

//改变是否是向量
const changeDirection = () => {
  let position = Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, pois.value.height)
  let id = deepCopy(pois.value.wayPointsEntityId)
  let entity
  // 获取实体
  // let entity = viewers.entities.getById(id);
  // 删除实体
  viewers.entities.removeById(id);
  if (pois.value.isPoiDirection) {
    pois.value.poiDirection = 0
    let modelMatrix = Cesium.Transforms.headingPitchRollToFixedFrame(
      position,
      new Cesium.HeadingPitchRoll(0, 0, 0)
    );
    entity = viewers.entities.add({
      position: position,
      id: id,
      model: {
        uri: '/img/arrow.glb', // 你的箭头模型的路径
        modelMatrix: modelMatrix,
        color: Cesium.Color.RED, // 设置模型颜色为白色
        scale: 1.0, // 初始大小
        minimumPixelSize: 10,
      },
      label: { // 添加标签
        text: pois.value.poiName, // 文字内容
        show: true, // 是否显示
        font: '20px sans-serif', // 字体和大小
        fillColor: Cesium.Color.WHITE, // 文字颜色
        outlineColor: Cesium.Color.BLACK, // 文字轮廓颜色
        outlineWidth: 2, // 文字轮廓宽度
        style: Cesium.LabelStyle.FILL_AND_OUTLINE, // 文字样式
        verticalOrigin: Cesium.VerticalOrigin.BOTTOM, // 垂直对齐方式
        pixelOffset: new Cesium.Cartesian2(0, -20) // 偏移量，使标签显示在模型的上方
      }
    });
  } else {
    pois.value.poiDirection = -1
    entity = viewers.entities.add({
      position: position,
      name: 'point',
      id: id,
      point: {
        pixelSize: 8,
        color: Cesium.Color.RED,
      },
      label: { // 添加标签
        text: pois.value.poiName, // 文字内容
        show: true, // 是否显示
        font: '20px sans-serif', // 字体和大小
        fillColor: Cesium.Color.WHITE, // 文字颜色
        outlineColor: Cesium.Color.BLACK, // 文字轮廓颜色
        outlineWidth: 2, // 文字轮廓宽度
        style: Cesium.LabelStyle.FILL_AND_OUTLINE, // 文字样式
        verticalOrigin: Cesium.VerticalOrigin.BOTTOM, // 垂直对齐方式
        pixelOffset: new Cesium.Cartesian2(0, -20) // 偏移量，使标签显示在模型的上方
      }
    })
  }
}

//修改poi点的方向使用不同的绘制函数，-1绘制的是无方向的点，大于0的是绘制有方向的箭头
const isDirection = () => {
  let positon
  if (pois.value.longitude) {
    positon = Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, pois.value.height)
  } else {
    positon = Cesium.Cartesian3.fromDegrees(113.282893525957, 23.375968549577436, 15.2)
  }
  let entity = viewers.entities.getById(pois.value.wayPointsEntityId)
  if (entity) {
    let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(pois.value.poiDirection), 0, 0);
    let orientation = Cesium.Transforms.headingPitchRollQuaternion(positon, hpr);
    // 设置模型的朝向
    entity.orientation = orientation;
  }
}

//点击切换控制器的type
const checkControlType = (type) => {
  draggeControl.space = 'world';
  draggeControl.setMode(type);
}
// 根据选中的节点key获取对应的数据
const findTreeNode = (treeData, key, parent = null) => {
  for (const iterator of treeData) {
    if (iterator.key == key) {
      if (iterator.key.includes('offset')) {
        return { parentNode: parent, currentNode: iterator };
      } else {
        return iterator;
      }
    } else {
      if (iterator.children && iterator.children.length > 0) {
        let result = findTreeNode(iterator.children, key, iterator);
        if (result) {
          return result;
        }
      }
    }
  }
}
//点击保存子级实体的数据
const clickSaveSubAgent = () => {
  let treeD = findTreeNode(agentConfigArray[0].children, selectedKeys.value[0])
  let subAgentData
  if (treeD.parentNode) {
    subAgentData = deepCopy(treeD.parentNode.parameters)
    if (subAgentData.asmKey == '') {
      delete subAgentData.asmKey
    }
    subAgentData.agentKey = route.query.agentKey
    subAgentData.childVolumeOffsets = []
    let seen = new Set();
    for (const iterator of treeD.parentNode.children) {
      //检查subagentKeyword不能为空并且不能重复
      if (!iterator.parameters.subagentKeyword) {
        message.error('子实体标识符不能为空')
        return
      }
      if (seen.has(iterator.parameters.subagentKeyword)) {
        message.error('子实体标识符不能重复')
        return
      }
      seen.add(iterator.parameters.subagentKeyword);
      delete iterator.parameters.entityUUID
      subAgentData.childVolumeOffsets.push(iterator.parameters)
    }
  } else {
    subAgentData = deepCopy(treeD.parameters)
    if (subAgentData.asmKey == '') {
      delete subAgentData.asmKey
    }
    subAgentData.agentKey = route.query.agentKey
  }
  saveSubAgent(subAgentData).then(res => {
    if (res.code == 200) {
      message.success('保存成功')
    }
  })
}

//改变选中的子实体的位置和角度
const changeSonEntityPosition = (data, type) => {
  // selectSubAgentModel
  let entity = scene.getObjectByProperty('uuid', data.entityUUID);
  if (type == 1) {
    entity.position.set(data.offsetx0, data.offsety0, data.offsetz0);
  } else {
    // 转换为弧度
    let x = THREE.MathUtils.degToRad(data.offsetroll0);
    let y = THREE.MathUtils.degToRad(data.offsetpitch0);
    let z = THREE.MathUtils.degToRad(data.offsetyaw0);
    entity.rotation.set(x, y, z);
  }
}

//点击对齐实体，展示选中偏移量
const alignEntity = (type) => {
  alignEntityForm.length = 0
  for (const iterator of selectedKeys.value) {
    let targetItem = findItem(iterator, agentConfigArray[0].children);
    switch (type) {
      case 'X':
        configTitle.value = 'X轴操作';
        alignEntityForm.push({
          offsetName: targetItem.title,
          type: type,
          key: iterator,
          entityUUID: targetItem.parameters.entityUUID,
          offsetValue: targetItem.parameters.offsetx0
        });
        multipleType.value = 1
        break;
      case 'Y':
        configTitle.value = 'Y轴操作';
        alignEntityForm.push({
          offsetName: targetItem.title,
          key: iterator,
          type: type,
          entityUUID: targetItem.parameters.entityUUID,
          offsetValue: targetItem.parameters.offsety0
        });
        multipleType.value = 1
        break;
      case 'Z':
        configTitle.value = 'Z轴操作';
        alignEntityForm.push({
          offsetName: targetItem.title,
          key: iterator,
          type: type,
          entityUUID: targetItem.parameters.entityUUID,
          offsetValue: targetItem.parameters.offsetz0
        });
        multipleType.value = 1
        break;
      case 'roll':
        configTitle.value = '滚转轴操作';
        alignEntityForm.push({
          offsetName: targetItem.title,
          key: iterator,
          type: type,
          entityUUID: targetItem.parameters.entityUUID,
          offsetValue: targetItem.parameters.offsetroll0
        });
        multipleType.value = 2
        break;
      case 'pitch':
        configTitle.value = '俯仰轴操作';
        alignEntityForm.push({
          offsetName: targetItem.title,
          key: iterator,
          type: type,
          entityUUID: targetItem.parameters.entityUUID,
          offsetValue: targetItem.parameters.offsetpitch0
        });
        multipleType.value = 2
        break;
      case 'yaw':
        configTitle.value = '方位轴操作';
        alignEntityForm.push({
          offsetName: targetItem.title,
          key: iterator,
          type: type,
          entityUUID: targetItem.parameters.entityUUID,
          offsetValue: targetItem.parameters.offsetyaw0
        });
        multipleType.value = 2
        break;
      default:
        break;
    }
  }
  let average = alignEntityForm.reduce((total, currentValue) => {
    return total + Number(currentValue.offsetValue)
  }, 0) / alignEntityForm.length
  alignEntityForm.push({
    offsetName: '平均值',
    type: 'average',
    offsetValue: average.toFixed(7)
  })
  alignEntityForm.push({
    offsetName: '对齐期望值',
    type: 'expect',
    offsetValue: average.toFixed(7)
  })
  if (type == 'X' || type == 'Y' || type == 'Z') {
    alignEntityForm.push({
      offsetName: '分散期望值',
      type: 'disperse',
      offsetValue: ''
    })
    alignEntityForm.push({
      offsetName: '偏移期望值',
      type: 'shift',
      offsetValue: ''
    })
  }
  isOODAofAxns.value = 12
}

//点击取消多选
const removeMultiple = () => {
  isOODAofAxns.value = 0
  for (const iterator of selectedKeys.value) {
    // let targetItem = itemMap.get(iterator)
    let targetItem = findItem(iterator, agentConfigArray[0].children);
    const entity = scene.getObjectByProperty('uuid', targetItem.parameters.entityUUID);
    entity.traverse(function (child) {
      if (child instanceof THREE.Mesh) {
        child.material.color.setHex(0xffffff); // 设置为白色
      }
    });
  }
  selectedKeys.value = []
  selectTreeNodeKey.value = ''
  selectSubAgentModel = null
  draggeControl.detach()
}

//添加子实体下的实例偏移量
const addOffsetFunction = async (treeKey) => {

  // let targetItem = itemMap.get(treeKey)
  let targetItem = findItem(treeKey, agentConfigArray[0].children);
  if (!targetItem.parameters.childAgentUrl) {
    message.error('请先选择组装关系子级！');
    targetItem.parameters.childVolume = 0
    return
  }
  targetItem.parameters.childVolume++
  let key = generateUniqueKey()
  let name = 'offset' + randomString(4)
  if (selectedKeys.value.length > 0 && selectedKeys.value[0].includes('offset')) {
    findTreeCopyData(agentConfigArray[0].children, key, name, childVolumeOffsetsConfig)
  } else {
    childVolumeOffsetsConfig = reactive({
      "subagentKeyword": "",
      "offsetName": '',
      "offsetNameI18n": "",
      "offsetKey": key,
      "offsetx0": 0,
      "offsety0": 0,
      "offsetz0": 0,
      "offsetroll0": 0,
      "offsetpitch0": 0,
      "offsetyaw0": 0,
      "movaxes": []
    })
  }
  childVolumeOffsetsConfig.offsetName = name
  let pushData = {
    key: key,
    title: name,
    parameters: childVolumeOffsetsConfig
  }
  targetItem.children.push(pushData)
  let modelUrl
  let modelSlim = modelUrlList.value.filter(item => {
    return item.sig === targetItem.parameters.childAgentUrl;
  });
  modelUrl = modelSlim[0].modelUrl
  // 创建加载器
  const gltf = await loadModel(targetItem.parameters.childAgentUrl);
  if (selectSubAgentModel) {
    selectSubAgentModel.traverse(function (child) {
      if (child instanceof THREE.Mesh) {
        child.material.color.setHex(0xffffff);
      }
    });
  }
  selectSubAgentModel = gltf.scene
  childVolumeOffsetsConfig.entityUUID = gltf.scene.uuid
  // 假设你的模型存储在变量model中
  gltf.scene.traverse(function (child) {
    if (child instanceof THREE.Mesh) {
      child.material.color.setHex(0x00ffff);
    }
  });
  scene.add(gltf.scene);
  loadingThree.value = false
  // draggeControl = new TransformControls(camera, renderer.domElement);
  //设置坐标轴
  draggeControl.attach(gltf.scene);
  draggeControl.addEventListener('change', function () {
    onTransformChange(selectSubAgentModel, 1);
  });
  itemMap.set(key, pushData);
  isOODAofAxns.value = 11
  selectAxnsKey.value = key
  selectedKeys.value = [key]
  selectTreeNodeKey.value = key
  expandedKeys.value.push(targetItem.key)
}

// 全局监听操作轴变换的函数
const onTransformChange = (scene, num) => {
  // 在旋转状态时手动将 space 设置为 'world'
  if (draggeControl.mode === 'rotate') {
    draggeControl.space = 'world';
  }
  // 获取当前的变换模式
  const mode = draggeControl.mode;
  // 根据不同的变换类型执行不同的操作
  switch (mode) {
    case 'translate':
      // 执行平移操作
      // 获取实体的当前位置、旋转和缩放信息
      if (num == 1) {
        if (childVolumeOffsetsConfig.entityUUID) {
          if(selectSubAgentModel) {
            if (childVolumeOffsetsConfig.entityUUID == selectSubAgentModel.uuid) {
              childVolumeOffsetsConfig.offsetx0 = Number(scene.position.x).toFixed(7)
              childVolumeOffsetsConfig.offsety0 = Number(scene.position.y).toFixed(7)
              childVolumeOffsetsConfig.offsetz0 = Number(scene.position.z).toFixed(7)
            }
          }
        }
      } else {
        if (fldmdsConfig.value.fieldModel == scene.uuid) {
          fldmdsConfig.value.offsetx = Number(scene.position.x).toFixed(7)
          fldmdsConfig.value.offsety = Number(scene.position.y).toFixed(7)
          fldmdsConfig.value.offsetz = Number(scene.position.z).toFixed(7)
        }
      }
      break;
    case 'rotate':
      if (num == 1) {
        if (childVolumeOffsetsConfig.entityUUID) {
          if(selectSubAgentModel) {
            if (childVolumeOffsetsConfig.entityUUID == selectSubAgentModel.uuid) {
              // 执行旋转操作
              childVolumeOffsetsConfig.offsetpitch0 = THREE.MathUtils.radToDeg(scene.rotation.y).toFixed(7);
              childVolumeOffsetsConfig.offsetroll0 = THREE.MathUtils.radToDeg(scene.rotation.x).toFixed(7);
              childVolumeOffsetsConfig.offsetyaw0 = THREE.MathUtils.radToDeg(scene.rotation.z).toFixed(7);
            }
          }
        }
      } else {

      }
      break;
    case 'scale':
      // 执行缩放操作
      console.log('Scale');
      break;
    default:
      break;
  }
}

//点击添加
const addSubAgentOffset = (treeKey, menuKey) => {
  if (menuKey == '2') {
    clickRemove(treeKey, 1)
  } else {
    addOffsetFunction(treeKey)
  }
}

//点击添加动力学中的动力参数
const addDynamics = (data) => {
  data.push({
    dynPluginName: "",
    dynKeyword: "",
    dynAsDefault: false,
    // dynSettings: {},
    dynSettings: "{}",
  })
}

//点击清除当前poi的geoJson的数据以及绘制的多边形
const cliReomoveGeoJsonData = () => {
  viewers.entities.removeById(pois.value.polygonEntityID);
  for (let id of pois.value.pointsEntitiesID) {
    viewers.entities.removeById(id);
  }
  pois.value.poiGeoJSON = {}
}

//递归agentConfigArray寻找key为selectTreeNodeKey的节点，修改其title
const findTreeName = (data, name) => {
  data.forEach(item => {
    if (item.key == selectedKeys.value[0]) {
      item.title = name
      if (pois.value.wayPointsEntityId) {
        // 获取实体
        let entity = viewers.entities.getById(pois.value.wayPointsEntityId);
        // 修改标签的文字内容
        entity.label.text = name;
      }
    } else {
      if (item.children) {
        if (item.children.length > 0) {
          findTreeName(item.children, name)
        }
      }
    }
  })
}

//总体保存在子级实体中设置局部不可用
let overSave = ref(false)

//改变当前子实体下的子项实例数量
const changeChildAgentVol = async (num) => {
  num = Number(num)
  let targetItem = findItem(selectedKeys.value[0], agentConfigArray[0].children);
  if (!targetItem.parameters.childAgentUrl) {
    message.error('请先选择组装关系子级！');
    subagents.childVolume = 0
    return
  }
  for (let index = 0; index < num; index++) {
    let key = generateUniqueKey()
    let name = 'offset' + index
    childVolumeOffsetsConfig = reactive({
      "subagentKeyword": "",
      "offsetName": '',
      "offsetNameI18n": "",
      "offsetKey": key,
      "offsetx0": 0,
      "offsety0": 0,
      "offsetz0": 0,
      "offsetroll0": 0,
      "offsetpitch0": 0,
      "offsetyaw0": 0,
      "movaxes": []
    })
    childVolumeOffsetsConfig.offsetName = name
    let pushData = {
      key: key,
      title: name,
      parameters: childVolumeOffsetsConfig
    }
    targetItem.children.push(pushData)
    // 创建加载器
    let modelUrl
    let modelSlim = modelUrlList.value.filter(item => {
      return item.sig === targetItem.parameters.childAgentUrl;
    });
    modelUrl = modelSlim[0].modelUrl
    const gltf = await loadModel(modelUrl);
    if (selectSubAgentModel) {
      selectSubAgentModel.traverse(function (child) {
        if (child instanceof THREE.Mesh) {
          child.material.color.setHex(0xffffff);
        }
      });
    }
    selectSubAgentModel = gltf.scene
    childVolumeOffsetsConfig.entityUUID = gltf.scene.uuid
    // 假设你的模型存储在变量model中
    gltf.scene.traverse(function (child) {
      if (child instanceof THREE.Mesh) {
        child.material.color.setHex(0x00ffff);
      }
    });
    // 将模型沿着X轴旋转180°
    gltf.scene.rotation.x = Math.PI;
    gltf.scene.rotation.y = -Math.PI;
    scene.add(gltf.scene);
    // draggeControl = new TransformControls(camera, renderer.domElement);
    //设置坐标轴
    draggeControl.attach(gltf.scene);
    draggeControl.addEventListener('change', function () {
      onTransformChange(selectSubAgentModel, 1);
    });
    itemMap.set(key, pushData);
    isOODAofAxns.value = 11
    selectAxnsKey.value = key
    selectedKeys.value = [key]
    selectTreeNodeKey.value = key
    expandedKeys.value.push(targetItem.key)
  }
  overSave.value = false
}
//当选择自己实体时获取到选中的实体的链接
const getChildAgentModelUrl = (url) => {
  subagents.childAgentUrl = url
}

//改变表单中的name同步修改treeName
const formNameChangeTreeName = (name) => {
  findTreeName(agentConfigArray[0].children, name)
}
//点击删除vardefs中的
const deleteVardefs = (dataList, index) => {
  // console.log(dataList,index)
  dataList.splice(index, 1)
}

//点击添加向vardefs数组中添加一条
const addVardefs = (dataList) => {
  if (!dataList) {
    dataList = []
  }
  collapseActive.value = 1
  dataList.push({
    varKeyword: "",
    varName: "",
    varNameI18n: "",
    i18nLabels: [],
    varType: "",
    stdCode: "",
    varSchema: '',
    varDecoratorSettings: '{}',
    varDecorator: '',
    varDefault: [],
    access: ''
  })
}

//抽屉关闭事件
const closeDrawer = () => {
  isOODAofAxns.value = 0
  // treeBbtndsVis.value = false
  // if(wayPRef.value){
  //   //清除地图中的绘制内容
  //   wayPRef.value.clearDraw()
  // }
}

const saveMenu = async (value, id) => {
  if (id) {
    //树选择到id
    selectedKeys.value = [id]
  }
  const targetChild = agentConfigArray[0].children.find(child => child.type == value);
  targetChild.children = []
  if (value == '15') {   //时空标注
    getTimeSpaceMark({ agentKey: route.query.agentKey }).then(res => {
      for (let index = 0; index < res.data.length; index++) {
        const element = res.data[index];
        //时空标注
        if (targetChild) {
          targetChild.children.push({
            key: element.tsmarkKey,
            title: element.tsmarkKeyword,
            parameters: reactive(element),
          });
        }
      }
    })
  } else if (value == '11') {  //行为树
    getBehaviorTree(route.query.agentKey).then(res => {
      for (let index = 0; index < res.data.length; index++) {
        const element = res.data[index];
        if (targetChild) {
          targetChild.children.push({
            key: element.btKey,
            title: element.btName,
            parameters: reactive(element),
          });
        }
      }
    })
  } else if (value == '12') { //条令
    getAllDoctrine({ agentKey: route.query.agentKey }).then(res => {
      for (let index = 0; index < res.data.length; index++) {
        const element = res.data[index];
        if (targetChild) {
          targetChild.children.push({
            key: element.doctSignature,
            title: element.doctName,
            parameters: element
          });
        }
      }
    })
  } else if (value == '9') {//动作/指令
    getAction({ agentKey: route.query.agentKey }).then(res => {
      for (let index = 0; index < res.data.length; index++) {
        const element = res.data[index];
        if (element.axnRunningPlan >= 100) {
          element.checkRunningPlan = 100
        } else {
          element.checkRunningPlan = element.axnRunningPlan
        }
        if (element.axnScript.length > 0) {
          element.axnScriptList = element.axnScript.join('\n')
        } else {
          element.axnScriptList = ''
        }
        if (element.vardefs) {
          if (element.vardefs.length > 0) {
            element.vardefs.map(item => {
              item.varDecoratorSettings = JSON.stringify(item.varDecoratorSettings, null, 2)
            })
          }
        }
        if (targetChild) {
          targetChild.children.push({
            key: element.scriptId,
            title: element.axnName,
            parameters: reactive(element)
          })
        }
      }
    })
  } else if (value == '10') { //ooda
    getAllOODAData({ agentKey: route.query.agentKey }).then(res => {
      for (let index = 0; index < res.data.length; index++) {
        const element = res.data[index];
        if (element.oodaScript.length > 0) {
          element.oodaScriptList = element.oodaScript.join('\n')
        }
        if (targetChild) {
          targetChild.children.push({
            key: element.scriptId,
            title: element.oodaName,
            parameters: reactive(element)
          })
        }
      }
    })
  } else if (value == '8') { // 参数
    getAllVariable(route.query.agentKey).then(res => {
      for (let index = 0; index < res.data.length; index++) {
        const element = res.data[index];
        if (targetChild) {
          targetChild.children.push({
            key: element.varSig,
            title: element.varName,
            parameters: reactive(element)
          })
        }
      }
    })
  } else if (value == '16') { // 评估指标
    getAllEval({
      agentKey: route.query.agentKey
    }).then(res => {
      for (let index = 0; index < res.data.length; index++) {
        const element = res.data[index];
        if (targetChild) {
          targetChild.children.push({
            key: element.evalIndexSig,
            title: element.evalIndexName,
            parameters: reactive(element)
          })
        }
      }
    })
  }
}

//点击触发上传poiGeoJson前的事件
const uploadgeoJsonBefore = (file) => {
  const reader = new FileReader();
  reader.onload = (e) => {
    try {
      const content = e.target.result;
      // 如果需要解析 JSON，可以使用 JSON.parse
      const geojson = JSON.parse(content);
      pois.value.poiGeoJSON = geojson
      wayPRef.value.loadWayPoint(geojson.features[0].geometry.type)
      message.success('上传成功！')
    } catch (error) {
      console.error('Error reading file:', error);
    }
  };
  reader.readAsText(file);
  //阻止自动上传
  return false
}

//点击清除
const clearDraw = () => {
  Modal.confirm({
    title: () => '确认清除吗？',
    icon: () => createVNode(ExclamationCircleOutlined),
    content: () => '',
    okText: () => t('message.ok'),
    okType: 'danger',
    cancelText: () => t('message.cancel'),
    onOk () {
      // wayPRef.value.clearDraw()
      if (isOODAofAxns.value == 8) {  //兴趣点
        viewers.entities.removeById(pois.value.wayPointsEntityId);
        pois.value.isShowClearPOI = false
        pois.value.poiPoint = []
        pois.value.longitude = ''
        pois.value.latitude = ''
        pois.value.height = 15.2
      } else if (isOODAofAxns.value == 6) { //路径点
        viewers.entities.removeById(wayPonintsDataConfig.wayLineEntityID);
        for (const wayPI of wayPonintsDataConfig.wayPointsEntityId) {
          viewers.entities.removeById(wayPI);
        }
        viewers.entities.removeById(wayPonintsDataConfig.modelEntity);
        
        wayPonintsDataConfig.isShowClear = false
        wayPonintsDataConfig.wps = []
        wayPonintsDataConfig.pointLon = null
        wayPonintsDataConfig.pointLat = null
        wayPonintsDataConfig.pointHei = null
        wayPonintsDataConfig.pointReferenceHei = null
        wayPonintsDataConfig.pointNumber = null
      }
    },
    onCancel () {
      console.log('Cancel');
    },
  });

}

//点击绘制任务路径线
const drawLine = () => {
  // message.success('请在地图中点击以绘制任务路径')
  message.success('请在地图中点击以绘制任务路径，左击选择路径点，右键空白处退出')
  wayPonintsDataConfig.isShowClear = true
  wayPRef.value.showCheckMap('line')
}

//点击绘制POI点
const drawPoint = (num) => {
  if(num === 1) {
    message.success('请在地图中点击以绘制不动点')
    wayPonintsDataConfig.isShowClear = true
    wayPRef.value.showCheckMap('point')
  }else {
    message.success('请在地图中点击以绘制POI点')
    pois.value.isShowClearPOI = true
    pois.value.poiGeoJSON = {}
    wayPRef.value.showCheckMap('point', pois.value.poiName)
  }
}

//点击绘制箭头
const drawPoiArrow = () => {
  message.success('请在地图中点击以绘制POI点')
  pois.value.isShowClearPOI = true
  pois.value.poiGeoJSON = {}
  wayPRef.value.showCheckMap('arrow', pois.value.poiName, pois.value.poiDirection)
}

//输入结束后光标离开输入框时触发改变任务路径位置和poi的修改，6为任务路径，8为poi
const changeWayPointLine = (num, value, index) => {
  if (isOODAofAxns.value == 6) {
    // if(index){
    if (num == 1) {
      wayPonintsDataConfig.wps[index].wpsCore[0] = value
    } else if (num == 2) {
      wayPonintsDataConfig.wps[index].wpsCore[1] = value
    } else if (num == 3) {
      wayPonintsDataConfig.wps[index].wpsCore[2] = value
    } else if (num == 4) {
      wayPonintsDataConfig.wps[index].wpsCore[3] = value
    } else if (num == 5) {
      wayPonintsDataConfig.wps[index].wpsCore[4] = value
    }
    let pos = Cesium.Cartesian3.fromDegrees(wayPonintsDataConfig.wps[index].longitude, wayPonintsDataConfig.wps[index].latitude, wayPonintsDataConfig.wps[index].height)
    let entity = viewers.entities.getById(wayPonintsDataConfig.wayPointsEntityId[index])
    entity.position = pos //改变点的位置
    const positions = wayPonintsDataConfig.wps.map(coord => {
      return Cesium.Cartesian3.fromDegrees(coord[0], coord[1], coord[2])
    })
    if (index == 0) {
      let model = viewers.entities.getById(wayPonintsDataConfig.modelEntity)
      model.position = pos //改变点的位置
    }


    // let getEntity = viewers.entities.getById(wayPonintsDataConfig.wayLineEntityID)
    // getEntity.polyline.positions = positions
    // 更新连接线的高度
    // let polylinePositions = new Cesium.CallbackProperty(() => {
    //   return ;
    // }, false);
    // // 将更新后的 CallbackProperty 赋值给 polyline.positions
    if (lineEntity) {
      const longitude = Cesium.Math.toRadians(wayPonintsDataConfig.wps[index].wpsCore[0]);
      const latitude = Cesium.Math.toRadians(wayPonintsDataConfig.wps[index].wpsCore[1]);
      const height = Number(wayPonintsDataConfig.wps[index].wpsCore[2]);
      lineEntity.polyline.positions = [
        Cesium.Cartesian3.fromRadians(longitude, latitude, 0),
        Cesium.Cartesian3.fromRadians(longitude, latitude, height)
      ];
    }
    // }
  } else if (isOODAofAxns.value == 8) {
    // 判断是多边形回显
    if (isCheckPolygenPoint.value) {
      // wayPRef.value.clearDraw()
      pois.value.pointsEntitiesID = []
      let polygenCopy = pois.value.poiGeoJSON.features[0].geometry.coordinates[0]
      polygenCopy[checkPolygenIndex] = [Number(pois.value.pointLon), Number(pois.value.pointLat)]
      polygonEntity = viewers.entities.add({ // 重新添加多边形
        polygon: {
          hierarchy: Cesium.Cartesian3.fromDegreesArray(polygenCopy.flat()),
          material: Cesium.Color.RED.withAlpha(0.5)
        }
      });
      polygenCopy.forEach((coord, index) => {
        const pointEntity = viewers.entities.add({
          position: Cesium.Cartesian3.fromDegrees(coord[0], coord[1]),
          point: {
            pixelSize: 10,
            color: Cesium.Color.YELLOW,
            outlineColor: Cesium.Color.BLACK,
            outlineWidth: 2
          },
          vertexIndex: index // 添加一个标识符
        });
        // 存储顶点实体，用于后续编辑
        pois.value.pointsEntitiesID.push(pointEntity.id)
      });
    } else {
      // 判断有没有绘制过POI
      if (pois.value.wayPointsEntityId) {
        if (pois.value.poiPoint) {
          if (pois.value.poiPoint.length > 0) {
            let pos = Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, pois.value.height)
            let entity = viewers.entities.getById(pois.value.wayPointsEntityId)
            entity.position = pos //改变点的位置
          }
        }
      } else {
        // 没有绘制过就去按照经纬度绘制一个
        let id = new Date().getTime()
        let entity
        if (pois.value.longitude && pois.value.latitude) {
          let position = Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, pois.value.height)
          if (pois.value.poiDirection < 0) {
            entity = viewers.entities.add({
              position: position,
              name: 'point',
              id: id,
              point: {
                pixelSize: 8,
                color: Cesium.Color.RED,
              },
              label: { // 添加标签
                text: pois.value.poiName, // 文字内容
                show: true, // 是否显示
                font: '20px sans-serif', // 字体和大小
                fillColor: Cesium.Color.WHITE, // 文字颜色
                outlineColor: Cesium.Color.BLACK, // 文字轮廓颜色
                outlineWidth: 2, // 文字轮廓宽度
                style: Cesium.LabelStyle.FILL_AND_OUTLINE, // 文字样式
                verticalOrigin: Cesium.VerticalOrigin.BOTTOM, // 垂直对齐方式
                pixelOffset: new Cesium.Cartesian2(0, -20) // 偏移量，使标签显示在模型的上方
              }
            })
          } else {
            let modelMatrix = Cesium.Transforms.headingPitchRollToFixedFrame(
              position,
              new Cesium.HeadingPitchRoll(0, 0, 0)
            );
            entity = viewers.entities.add({
              position: position,
              id: id,
              model: {
                uri: '/img/arrow.glb', // 你的箭头模型的路径
                modelMatrix: modelMatrix,
                color: Cesium.Color.RED, // 设置模型颜色为白色
                scale: 1.0, // 初始大小
                minimumPixelSize: 10,
              },
              label: { // 添加标签
                text: pois.value.poiName, // 文字内容
                show: true, // 是否显示
                font: '20px sans-serif', // 字体和大小
                fillColor: Cesium.Color.WHITE, // 文字颜色
                outlineColor: Cesium.Color.BLACK, // 文字轮廓颜色
                outlineWidth: 2, // 文字轮廓宽度
                style: Cesium.LabelStyle.FILL_AND_OUTLINE, // 文字样式
                verticalOrigin: Cesium.VerticalOrigin.BOTTOM, // 垂直对齐方式
                pixelOffset: new Cesium.Cartesian2(0, -20) // 偏移量，使标签显示在模型的上方
              }
            });
          }
          poiLabels.value.push(entity.label)
          let pointData = {
            lineData: {
              point: [pois.value.longitude, pois.value.latitude, pois.value.height]
            }
          }
          canvasPoiFunc(pointData, id, viewers, 1)
          pois.value.isShowClearPOI = true

        }
      }
      viewers.camera.flyTo({
        destination: Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, 2000),
        orientation: {
          roll: 0.0
        },
        duration: 2
      });
    }
  }
}
//递归比对点击的数据
const findNodeAndParent = (nodes, targetKey, parent = null) => {
  for (let i = 0; i < nodes.length; i++) {
    const node = nodes[i];
    if (node.key === targetKey) {
      return { node, parent, index: i }; // 找到匹配的节点及其父节点
    }
    if (node.children) {
      const result = findNodeAndParent(node.children, targetKey, node);
      if (result.node) {
        return result; // 在子节点中找到匹配的节点
      }
    }
  }
  return { node: null, parent: null, index: -1 }; // 未找到匹配的节点
}

//右键删除poi时调用删除poi的接口
const deletePOIs = (parent, index) => {
  deleteAgentPOIs({
    agentKey: route.query.agentKey,
    poiKey: parent.children[index].parameters.poiKey,
  }).then(res => {
    if (res.code == 200) {
      parent.children.splice(index, 1);
      message.success('删除成功！')
    }
  })
}

//右键删除ooda
const deleteOoda = (parent, index) => {
  deleteOODAData({
    agentKey: route.query.agentKey,
    scriptId: parent.children[index].parameters.scriptId,
  }).then(res => {
    if (res.code == 200) {
      parent.children.splice(index, 1);
      message.success('删除成功！')
    }
  })
}

//右键删除任务路径
const deleteWaypoints = (parent, index) => {
  deleteWps({
    agentKey: route.query.agentKey,
    wpsKey: parent.children[index].parameters.wpsKey,
  }).then(res => {
    if (res.code == 200) {
      parent.children.splice(index, 1);
      message.success('删除成功！')
    }
  })
}

//点击删除
const clickRemove = (treeKey, num) => {
  // 调用递归函数查找节点及其父节点
  const { node, parent, index } = findNodeAndParent(agentConfigArray, treeKey);
  // console.log(parent,'删除')
  if (node) {
    // 在这里使用节点的全部数据
    if (node.agentData) {
      node.agentData.parent.remove(node.agentData); // 从场景中移除对象
      draggeControl.detach()
    }
    // 从父节点的 children 数组中删除该节点
    if (parent && index >= 0) {
      if (parent.key == '6-1') {
        if (parent.children[index].parameters.poiKey == '') {
          parent.children.splice(index, 1);
        } else {
          deletePOIs(parent, index)
        }
      } else if (parent.key == '15-1') {
        // console.log(parent.key,parent)
        if (parent.children[index].parameters.btKey == '') {
          parent.children.splice(index, 1);
        } else {
          deleteTimeSpace(parent, index)
        }
      } else if (parent.key == '16-1') {
        if (!parent.children[index].parameters.evalIndexSig) {
          parent.children.splice(index, 1);
          message.success('删除成功！')
        } else {
          deleteEvaluation(parent, index)
        }
      } else if (parent.key == '10-1') {
        if (!parent.children[index].parameters.scriptId) {
          parent.children.splice(index, 1);
        } else {
          deleteOoda(parent, index)
        }
      } else if (parent.key == '5-1') {
        if (parent.children[index].parameters.wpsKey == '') {
          parent.children.splice(index, 1);
        } else {
          deleteWaypoints(parent, index)
        }
      }
      else if (parent.key == '13-1') {
        // console.log(parent.key,parent)
        if (parent.children[index].parameters.btKey == '') {
          parent.children.splice(index, 1);
        } else {
          deleteProtocol(parent, index)
        }
      }
      else if (parent.key == '11-1') {
        if (parent.children[index].parameters.btKey == '') {
          parent.children.splice(index, 1);
        } else {
          deleteTree(parent, index)
        }

      } else if (parent.key == '12-1') {
        if (parent.children[index].parameters.doctSignature == '') {
          parent.children.splice(index, 1);
        } else {
          deleteDoc(parent, index)
        }

      } else if (parent.key == '8-1') {
        if (!parent.children[index].parameters.varSig) {
          parent.children.splice(index, 1);
          message.success('删除成功！')
        } else {
          deleteVariable({
            agentKey: route.query.agentKey,
            varKeyword: parent.children[index].parameters.varKeyword,
            varSig: parent.children[index].parameters.varSig
          }).then(res => {
            if (res.code == 200) {
              parent.children.splice(index, 1);
              message.success('删除成功！')
            }
          })
        }
      } else if (parent.key == '9-1') {
        if (!parent.children[index].parameters.scriptId) {
          parent.children.splice(index, 1);
          message.success('删除成功！')
        } else {
          deleteAction({
            agentKey: route.query.agentKey,
            scriptId: parent.children[index].parameters.scriptId,
          }).then(res => {
            if (res.code == 200) {
              parent.children.splice(index, 1);
              message.success('删除成功！')
            }
          })
        }
      }
      else if (parent.key.startsWith('1-1-')) {
        if (node.parameters.entityUUID) {
          let model = scene.getObjectByProperty('uuid', node.parameters.entityUUID);
          scene.remove(model);
        }
        parent.children.splice(index, 1);
        if (parent.parameters.childVolumeOffsets.length > 0) {
          parent.parameters.childVolumeOffsets.splice(index, 1);
        }
      } else if (parent.key == '4-1') {
        //感知范围/感知范围集合
        if (node.fieldModel) {
          let model = scene.getObjectByProperty('uuid', node.fieldModel);
          scene.remove(model);
        } else {
          let model = scene.getObjectByProperty('uuid', node.agentData.uuid);
          scene.remove(model);
        }

        parent.children.splice(index, 1);

      }
      else {
        // 定义一个映射，将 key 映射到 agentConfig 中对应的属性
        const dynamicsConfigMap = {
          'taskDynamics': 'missionableDynamics',
          'positionDynamics': 'locatableDynamics',
          'guidanceDynamics': 'navigatableDynamics',
          'rojectileDynamics': 'freelanceableDynamics' // 注意这里应该是 'projectileDynamics' 而不是 'rojectileDynamics'
        };

        // 删除 parent.children 中指定 index 的元素
        parent.children.splice(index, 1);

        // 根据 node.key 清空对应的 agentConfig 属性
        const nodeKey = node.key;
        if (dynamicsConfigMap[nodeKey]) {
          agentConfig[dynamicsConfigMap[nodeKey]] = [];
        }

        // 根据 parent.key 更新对应的 agentConfig 属性
        const parentKey = parent.key;
        if (dynamicsConfigMap[parentKey]) {
          agentConfig[dynamicsConfigMap[parentKey]] = parent.children;
        }
        // 保存数据
        saveComData();
      }
    }
  }
  isOODAofAxns.value = 0
}

//代码编辑器
const codeValuedomainSettings = (e) => {
  domainConfig.value.sensorCorePluginSettings = e
}
const codeValuewayPonintsSettings = (e) => {
  wayPonintsDataConfig.wpsPathPlannerSettings = e
}
const codeValuefldmdsConfigSettings = (e) => {
  fldmdsConfig.value.sensorFusionUnitSettings = e
}

//代码编辑器
const codeValue = (e) => {
  oodaConfig.oodaScriptList = e
}

//根据key获取Agent详情
const getAgentDetails = async (key) => {
  getAgentById({
    id: key
  }).then(async (res) => {
    if (res.code == 200) {
      agentConfig = reactive(res.data)
      cognitiveConfig.value = agentConfig.cognitiveConfig
      if (agentConfig.agentJetdsCodes == null) {
        agentConfig.agentJetdsCodes = []
      }
      let modelSlim = modelUrlList.value.filter(item => {
        return item.sig === res.data.modelUrlSlim;
      });
      if (modelSlim.length > 0 && modelSlim[0].modelUrl) {
        AgentModelUrl.value = modelSlim[0].modelUrl;
        if (modelSlim[0].mapIconUrl) {
          agentConfig.symbolName = modelSlim[0].mapIconUrl.url  //二维icon赋值
          agentConfig.thumbnail = modelSlim[0].thumbnail.url
        }

      }
      if (agentConfig.modelUrlSymbols) {
        if (agentConfig.modelUrlSymbols.length > 0) {
          // agentConfig.symbolName = agentConfig.modelUrlSymbols[0].symbolName
          // agentConfig.symbolSeries = agentConfig.modelUrlSymbols[0].symbolSeries
        }
      }
      if (route.query.type == 'Instagent') {
        THREE.Object3D.DEFAULT_UP = new THREE.Vector3(0, 0, 1);
        initCanvasModal()
      }
      agentConfigArray[0].title = res.data.agentName
      agentConfigArray[0].key = res.data.agentKey
      agentConfigArray[0].formDataNode = res.data
      expandedKeys.value.push(res.data.agentKey)
      selectedKeys.value = []

      //动力学
      const dynamicData = agentConfigArray[0].children.find(child => child.type === '3');
      const processDynamics = (dynamicsArray, title, key) => {
        if (dynamicsArray.length > 0) {
          if (dynamicData) {
            const dynamicsNode = {
              title: title,
              key: key,
              hidden: false,
              children: [],
            };
            dynamicData.children.push(dynamicsNode);
            dynamicsArray.map(item => {
              if (item.dynSettings.pluginDefaultSettings) {
                item.dynSettings.pluginDefaultSettings = JSON.parse(item.dynSettings.pluginDefaultSettings)
              }
              item.dynSettings = JSON.stringify(item.dynSettings, null, 2);
              dynamicsNode.children.push({
                title: title + (dynamicsNode.children.length + 1),
                key: item.dynKeyword,
                dynamics: { ...item },
                hidden: false,
              });
            });
          }
        }
      };
      // 任务动力学
      processDynamics(agentConfig.missionableDynamics, '任务动力学', 'taskDynamics');
      // 位置动力学
      processDynamics(agentConfig.locatableDynamics, '位置动力学', 'positionDynamics');
      // 制导动力学
      processDynamics(agentConfig.navigatableDynamics, '制导动力学', 'guidanceDynamics');
      // 抛体动力学
      processDynamics(agentConfig.freelanceableDynamics, '抛体动力学', 'rojectileDynamics');
      //动作/指令
      if (res.data.axns) {
        const targetChild = agentConfigArray[0].children.find(child => child.type === '9');
        for (let index = 0; index < res.data.axns.length; index++) {
          const element = res.data.axns[index];
          // element.axnRunningPlan = deepCopy(agentAxnsConfig.checkRunningPlan)
          if (element.axnRunningPlan >= 100) {
            element.checkRunningPlan = 100
          } else {
            element.checkRunningPlan = element.axnRunningPlan
          }
          if (element.axnScript.length > 0) {
            element.axnScriptList = element.axnScript.join('\n')
          } else {
            element.axnScriptList = ''
          }
          if (element.vardefs) {
            if (element.vardefs.length > 0) {
              element.vardefs.map(item => {
                item.varDecoratorSettings = JSON.stringify(item.varDecoratorSettings, null, 2)
              })
            }
          }
          //动作/指令
          if (targetChild) {
            targetChild.children.push({
              key: element.scriptId,
              title: element.axnName,
              parameters: reactive(element)
            })
          }
          // agentConfigArray[0].children[9].children.push({
          //   key: element.scriptId,
          //   title: element.axnName,
          //   parameters: reactive(element)
          // })
        }
      }
      //时空标注
      if (res.data.tsmarks) {
        const targetChild = agentConfigArray[0].children.find(child => child.type === '15');
        for (let index = 0; index < res.data.tsmarks.length; index++) {
          const element = res.data.tsmarks[index];
          if (targetChild) {
            // 在找到的 children 的 children 数组中进行 push 操作
            targetChild.children.push({
              key: element.tsmarkKey,
              title: element.tsmarkKeyword,
              parameters: reactive(element),
            });
          }
        }
      }
      if (res.data.commStackConfig) {  //协议栈
        protocolConfig.value = res.data.commStackConfig
        if (res.data.commStackConfig.commStacks) {
          const targetChild = agentConfigArray[0].children.find(child => child.type === '13');
          for (let index = 0; index < res.data.commStackConfig.commStacks.length; index++) {
            const element = res.data.commStackConfig.commStacks[index];
            //协议
            if (targetChild) {
              // 在找到的 children 的 children 数组中进行 push 操作
              targetChild.children.push({
                key: element.commStackKey,
                title: '协议' + element.usage,
                parameters: reactive(element),
              });
            }
          }
        }
      }
      if (res.data.cognitiveConfig) {//认知模型
        if (res.data.cognitiveConfig.plugins) {
          if (res.data.cognitiveConfig.plugins.length > 0) {
            cognitiveConfig.value.plugins = res.data.cognitiveConfig.plugins
          }
        }
      }
      if (res.data.bts) { //行为树
        for (let index = 0; index < res.data.bts.length; index++) {
          const element = res.data.bts[index];
          if (element.btnds) {
            element.btnds.forEach(item => {
              if (item.btndScript.length > 0) {
                item.btndScriptList = item.btndScript.join('\n')
              } else {
                // 默认赋值
                item.btndScriptList = "var modsigsrch := smd_select_with(fldid, FMD_WKMD_SEARCH);smd_operate_orient(fldid, modsigsrch , pitch, azimuth, FMD_WKMD_SEARCH);"
              }
            })
          }
        }
        //行为树
        const targetChild = agentConfigArray[0].children.find(child => child.type === '11');
        if (targetChild) {
          targetChild.children = res.data.bts.map(element => ({
            key: element.btKey,
            title: element.btName,
            parameters: reactive(element)
          }))
        }
        // agentConfigArray[0].children[11].children = res.data.bts.map(element => ({
        //   key: element.btKey,
        //   title: "行为树" + element.btName,
        //   parameters: reactive(element)
        // }))

      }
      //条令节点数据
      if (res.data.doctrines) {
        if (res.data.doctrines.length > 0) {
          const targetChild = agentConfigArray[0].children.find(child => child.type === '12');
          for (let i = 0; i < res.data.doctrines.length; i++) {
            const e = res.data.doctrines[i];
            // if (e.oodaScript.length > 0) {
            //   e.oodaScriptList = e.oodaScript.join('\n')
            // }
            if (targetChild) {
              targetChild.children.push({
                key: e.doctSignature,
                title: e.doctName,
                parameters: e
              })
            }

          }
        }
      }
      // OODA节点数据
      if (res.data.oodas.length > 0) {
        const targetChild = agentConfigArray[0].children.find(child => child.type === '10');
        for (let i = 0; i < res.data.oodas.length; i++) {
          const e = res.data.oodas[i];
          if (e.oodaScript.length > 0) {
            e.oodaScriptList = e.oodaScript.join('\n')
          }
          if (targetChild) {
            targetChild.children.push({
              key: e.scriptId,
              title: e.oodaName,
              parameters: reactive(e)
            })
          }

        }
      }
      // 评估指标节点数据
      if (res.data.evalIndexes.length > 0) {
        const targetChild = agentConfigArray[0].children.find(child => child.type === '16');
        for (let i = 0; i < res.data.evalIndexes.length; i++) {
          const e = res.data.evalIndexes[i];
          if (e.evalIndexScripts.length > 0) {
            e.evalIndexScriptsList = e.evalIndexScripts.join('\n')
          }
          if (targetChild) {
            targetChild.children.push({
              key: e.evalIndexSig,
              title: e.evalIndexName,
              parameters: reactive(e)
            })
          }
        }
      }
      //子实体相关数据赋值
      if (res.data.subagents) {
        const targetChild = agentConfigArray[0].children.find(child => child.type === '1');
        for (let i = 0; i < res.data.subagents.length; i++) {
          const e = res.data.subagents[i];
          if (targetChild) {
            targetChild.children.push({
              key: '1-1-' + i,
              title: e.asmName,
              children: [],
              parameters: reactive(e)
            })
          }
          // agentConfigArray[0].children[0].children.push({
          //   key: '1-1-' + i,
          //   title: e.asmName,
          //   children: [],
          //   parameters: reactive(e)
          // })
          for (const itemOffset of e.childVolumeOffsets) {
            // 创建加载器
            e.childAgentUrl = ''
            getChildModelUrl(e.agentChild, e, itemOffset, i)
          }
        }
      }
      //参数相关数据赋值
      if (res.data.vardefs) {
        const targetChild = agentConfigArray[0].children.find(child => child.type === '8');
        for (let i = 0; i < res.data.vardefs.length; i++) {
          const e = res.data.vardefs[i];
          if (e.varSchema == null) {
            e.varSchema = ''
          } else {
            e.varSchema = JSON.stringify(e.varSchema)
          }
          if (e.varDecoratorSettings) {
            e.varDecoratorSettings = JSON.stringify(e.varDecoratorSettings)
          } else {
            e.varDecoratorSettings = '{}'
          }
          if (targetChild) {
            targetChild.children.push({
              key: e.varSig,
              title: e.varName,
              parameters: reactive(e)
            })
          }
          // agentConfigArray[0].children[8].children.push({
          //   key: e.varSig,
          //   title: e.varName,
          //   parameters: reactive(e)
          // })
        }
      }

      //pois数据赋值
      if (res.data.pois) {
        const targetChild = agentConfigArray[0].children.find(child => child.type === '6');
        for (let i = 0; i < res.data.pois.length; i++) {
          if (selectedKeys.value.length > 0) {
            if (saveSelectedName == i) {
              selectedKeys.value[0] = res.data.pois[i].poiKey
              isOODAofAxns.value = 8
            }
          }
          const e = res.data.pois[i];
          e.longitude = e.poiPoint[0]
          e.latitude = e.poiPoint[1]
          e.height = e.poiPoint[2]
          if (e.poiDirection < 0) {
            e.isPoiDirection = false
          } else {
            e.isPoiDirection = true
          }
          if (e.poiVarDefs == null) {
            e.poiVarDefs = []
          } else {
            for (const item of e.poiVarDefs) {
              if (item.varDecoratorSettings == null) {
                item.varDecoratorSettings = ''
              } else {
                item.varDecoratorSettings = JSON.stringify(item.varDecoratorSettings, null, 2)
              }
              if (item.varSchema == null) {
                item.varSchema = ''
              } else {
                item.varSchema = JSON.stringify(item.varSchema, null, 2)
              }
            }
          }
          if (targetChild) {
            targetChild.children.push({
              key: e.poiKey,
              title: e.poiName,
              parameters: reactive(e)
            })
          }
          // agentConfigArray[0].children[6].children.push({
          //   key: e.poiKey,
          //   title: e.poiName,
          //   parameters: reactive(e)
          // })
        }
      }
      // selectedModel = deepCopy(sonModelList.value[2])
      if (res.data.fldmds) {  //感知范围集合/感知范围
        const targetChild = agentConfigArray[0].children.find(child => child.type === '4');
        for (let flI = 0; flI < res.data.fldmds.length; flI++) {
          const fldE = res.data.fldmds[flI];
          let fldePosition = new THREE.Vector3(fldE.offsetx, fldE.offsety, fldE.offsetz);
          //创建感知范围集合的方法
          const fields = createField(fldePosition)
          // fields.add(agentCombination)
          fields.name = 'fields' + flI
          scene.add(fields)
          // intersects[0].object.userData.field = fields;
          // draggeControl.detach()
          // // 创建一个TransformControls并将整个感知范围集合组合传递给它
          // draggeControl.attach(fields);
          if (targetChild) {
            targetChild.children.push({
              key: fldE.fldmdkey,
              title: fldE.fldmdName,
              fieldData: fldE,
              fieldModel: fields.uuid,
              children: []
            })
          }
          // agentConfigArray[0].children[3].children.push({
          //   key: fldE.fldmdkey,
          //   title: fldE.fldmdName,
          //   fieldData: fldE,
          //   fieldModel: fields.uuid,
          //   children: []
          // })
          if (fldE.smds) {
            for (let fldISmds = 0; fldISmds < fldE.smds.length; fldISmds++) {
              const fldESmds = fldE.smds[fldISmds];
              let key = fldESmds.modsig + generateRandomId(6)
              // fldESmds.radius 圆的半径，回显感知范围和圆
              let agentCombination = createCircleCombination(new THREE.Vector3(0, 0, 0), 1, fldESmds.dpch, fldESmds.dazm, key)
              // selectedModel.key = generateUniqueId('radra')
              fields.add(agentCombination)
              // agentConfigArray[0].children[1].children[flI]
              if (targetChild) {
                targetChild.children[flI].children.push({
                  key: key,
                  title: '感知范围' + fldISmds,
                  data: fldESmds
                })
              }
              // agentConfigArray[0].children[3].children[flI].children.push({
              //   key: key,
              //   title: '感知范围' + fldISmds,
              //   data: fldESmds
              // })
            }
          }
        }
      }

      // fldmdsConfig = agentConfigArray[0].children[3].children[0].fieldData
      // 假设cartesianPositions是笛卡尔坐标数组
      // 删除原点的坐标，然后后面随机一个设置一个经纬度为原点
      // res.data.waypoints[0].wps.shift()
      if (res.data.waypoints.length > 0) {
        const targetChild = agentConfigArray[0].children.find(child => child.type === '5');
        for (let wayPointI = 0; wayPointI < res.data.waypoints.length; wayPointI++) {
          const wayPointE = res.data.waypoints[wayPointI];
          wayPointE.wpsTalk = ''
          //因为存储的是第一个点为原点，后续点为原点的相对坐标，所以现在需要转换为经纬度以展示出来
          let cartographicPositions = [];
          wayPointE.wps = wayPointE.wps.map((point) => {
            let cartesianPoint = new Cesium.Cartesian3(point.wpsCore[0], point.wpsCore[1], point.wpsCore[2]);
            // let cartographicPoint = Cesium.Cartographic.fromCartesian(cartesianPoint);
            let longitude = point.wpsCore[0]
            let latitude = point.wpsCore[1]
            let height = point.wpsCore[2]
            return {
              longitude: Number(longitude).toFixed(7),
              latitude: Number(latitude).toFixed(7),
              height: Number(height),
              pointReferenceHei: point.wpsCore[3],
              wpsCore: point.wpsCore,
              number: point.wpsCore[4],
              useExt: point.useExt,
              speed: point.speed,
              roll: point.roll,
              pitch: point.pitch,
              yaw: point.yaw,
              yawEx: point.yawEx
            };
          });
          //转换为相对坐标的
          // let cartographicPositions = [];
          // for (let i = 0; i < wayPointE.wps.length; i++) {
          //   const relativeCartesian = new Cesium.Cartesian3(wayPointE.wps[i][0], wayPointE.wps[i][1], wayPointE.wps[i][2]);
          //   let firstCartesian = Cesium.Cartesian3.fromDegrees(104.47242229215728, 41.61503305568008,0);
          //   const cartesian = Cesium.Cartesian3.add(firstCartesian, relativeCartesian, new Cesium.Cartesian3());
          //   const cartographic = Cesium.Ellipsoid.WGS84.cartesianToCartographic(cartesian);
          //   // 将经度和纬度存储为度数
          //   const lng = Cesium.Math.toDegrees(cartographic.longitude);
          //   const lat = Cesium.Math.toDegrees(cartographic.latitude);
          //   const height = cartographic.height;
          //   cartographicPositions.push([lng, lat, 500,0,0]);
          // }
          // wayPointE.wps = cartographicPositions
          if (targetChild) {
            targetChild.children.push({
              key: wayPointE.wpsKey,
              title: '任务路径' + wayPointI,
              parameters: reactive(wayPointE)
            })
          }
          // agentConfigArray[0].children[5].children.push({
          //   key: wayPointE.wpsKey,
          //   title: '任务路径' + wayPointI,
          //   parameters: reactive(wayPointE)
          // })
        }
      }
      if (res.data.pois && wayPRef.value) {
        nextTick(() => {
          wayPRef.value.loadWayPoint('poi')
        })
      }
      if (res.data.waypoints.length > 0 && wayPRef.value) {
        nextTick(() => {
          wayPRef.value.loadWayPoint('wayPoint')
        })
      }
      buildItemMap(agentConfigArray[0].children);

      //渲染后保存，防止二维icon没有更新
      // saveComData(1)

      // agentConfigArray[0].children[1].children
    } else {
      message.error('获取Agent失败')
    }
  })
}

const getChildModelUrl = async (id, e, data, index) => {
  getAgentById({
    id
  }).then(async (res) => {
    if (res.code == 200) {
      let modelSlim = modelUrlList.value.filter(item => {
        return res.data.modelUrlSlim === item.sig;
      });
      e.childAgentUrl = modelSlim[0].modelUrl
      const gltf = await loadModel(e.childAgentUrl);
      data.entityUUID = gltf.scene.uuid
      gltf.scene.position.set(data.offsetx0, data.offsety0, data.offsetz0);
      // 转换为弧度
      let x = THREE.MathUtils.degToRad(data.offsetroll0);
      let y = THREE.MathUtils.degToRad(data.offsetpitch0);
      let z = THREE.MathUtils.degToRad(data.offsetyaw0);
      gltf.scene.rotation.set(x, y, z);
      scene.add(gltf.scene);
      agentConfigArray[0].children[0].children[index].children.push({
        key: data.offsetKey,
        title: data.offsetName,
        parameters: reactive(data)
      })
    }
  })
}

//点击绘制的地图点获取到对应的经纬度，显示弹窗修改该经纬度的值
const linePointData = (data) => {
  data.height = 500
  wayPonintsDataConfig.isCheckLinePoint = true
  let minDistance = Infinity
  const position = new Cesium.Cartesian3(data.lng, data.lat);
  if (wayPonintsDataConfig.wps) {
    if (wayPonintsDataConfig.wps.length > 0) {
      for (let i = 0; i < wayPonintsDataConfig.wps.length; i++) {
        // for (let wayIndex = 0; wayIndex < wayPonintsDataConfig.wps[i].wpsCore.length; wayIndex++) {
        let lineP = new Cesium.Cartesian3(wayPonintsDataConfig.wps[i].wpsCore[0], wayPonintsDataConfig.wps[i].wpsCore[1])
        const dist = Cesium.Cartesian3.distance(position, lineP)
        if (dist < minDistance) {
          wayPonintsDataConfig.pointLon = Number(wayPonintsDataConfig.wps[i].wpsCore[0])
          wayPonintsDataConfig.pointLat = Number(wayPonintsDataConfig.wps[i].wpsCore[1])
          wayPonintsDataConfig.pointHei = Number(wayPonintsDataConfig.wps[i].wpsCore[2])
          wayPonintsDataConfig.pointReferenceHei = wayPonintsDataConfig.wps[i].wpsCore[3]
          wayPonintsDataConfig.pointNumber = wayPonintsDataConfig.wps[i].wpsCore[4]
          wayPointsIndex.value = i
          minDistance = dist
        }
        // }

      }
    }
  }

}
let lineEntity = null;

//回显任务路径点
const wayPointReload = (viewer) => {
  for (const wapsTree of agentConfigArray[0].children[5].children) {
  wapsTree.parameters.wayPointsEntityId = []
  let wayPointId = []
  const pointList = [];
  if (!wapsTree.parameters.wps) {
    return
  }
  
  // 检查是否所有点都相同
  let allSamePosition = true;
  const firstPoint = wapsTree.parameters.wps[0];
  for (let i = 1; i < wapsTree.parameters.wps.length; i++) {
    const point = wapsTree.parameters.wps[i];
    if (point.longitude !== firstPoint.longitude || 
        point.latitude !== firstPoint.latitude || 
        point.height !== firstPoint.height) {
      allSamePosition = false;
      break;
    }
  }
  
  for (let index = 0; index < wapsTree.parameters.wps.length; index++) {
    const element = wapsTree.parameters.wps[index];
    
    // 如果所有点位置相同，给每个点添加微小偏移
    let longitude = element.longitude;
    let latitude = element.latitude;
    let height = element.height;
    
    if (allSamePosition && index > 0) {
      // 添加微小偏移以避免完全重叠的点
      longitude += 0.0000001 * index;
      latitude += 0.0000001 * index;
    }
    
    const cart = Cesium.Cartesian3.fromDegrees(longitude, latitude, height);
    let pointWay = viewer.entities.add({
      position: cart,
      point: {
        pixelSize: 8,
        color: Cesium.Color.BLUE,
      }
    })
    pointList.push(pointWay);
    wayPointId.push(pointWay)
  }
  
  // 检查点列表长度，确保至少有两个不同位置的点
  if (pointList.length < 2 || allSamePosition) {
    // 如果只有一个点或所有点位置相同，不创建线段
    wapsTree.parameters.wayLineEntityID = null;
  } else {
    let wayLineEntity = viewer.entities.add({
      polyline: {
        positions: new Cesium.CallbackProperty(() => {
          return pointList.map(point => point.position.getValue(Cesium.JulianDate.now()));
        }, false),
        width: 2,
        material: Cesium.Color.RED,
        clampToGround: false,
      }
    });
    wapsTree.parameters.wayLineEntityID = wayLineEntity.id;
  }
  
  for (const wayPE of wayPointId) {
    wapsTree.parameters.wayPointsEntityId.push(wayPE.id)
  }
  
  if (wayPointId.length > 0) {
    wapsTree.parameters.isShowClear = true
  }
}
  let selectedPoint = null;
  let ellipseEntity = null;
  let isEditing = false;
  let originalPosition
  let selectedPolygon
  const handler = new Cesium.ScreenSpaceEventHandler(viewer.scene.canvas);
  handler.setInputAction((movement) => {
    const pickedObject = viewer.scene.pick(movement.position);
    if (!pickedObject || wayPonintsDataConfig.wayPointsEntityId.length <= 0) {
      return
    }
    if (wayPonintsDataConfig.wayPointsEntityId.includes(pickedObject.id.id)) {
      if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && pickedObject.id.point) {
        // 如果已经选中了一个点，那么删除之前创建的椭圆和线
        if (selectedPoint) {
          viewer.entities.remove(ellipseEntity);
          viewer.entities.remove(lineEntity);
        }
        message.success('请点击创建的绿色面以编辑位置')
        selectedPoint = pickedObject.id;
        const position = selectedPoint.position.getValue(Cesium.JulianDate.now());
        const cartographic = Cesium.Cartographic.fromCartesian(position);
        const longitude = Cesium.Math.toDegrees(cartographic.longitude);
        const latitude = Cesium.Math.toDegrees(cartographic.latitude);
        // 创建一个椭圆实体
        ellipseEntity = viewer.entities.add({
          position: Cesium.Cartesian3.fromDegrees(longitude, latitude, 0),
          ellipse: {
            semiMinorAxis: 20.0,
            semiMajorAxis: 20.0,
            height: 0,
            material: Cesium.Color.GREEN.withAlpha(0.5),
            outline: true,
            outlineColor: Cesium.Color.BLACK,
            distanceDisplayCondition: new Cesium.DistanceDisplayCondition(0, 20000)
          }
        });
        // 创建一条线连接选中的点和椭圆
        lineEntity = viewer.entities.add({
          polyline: {
            positions: [position, Cesium.Cartesian3.fromDegrees(longitude, latitude, 0)],
            width: 1,
            material: Cesium.Color.WHITE
          }
        });
      } else {
        // 如果点击的不是一个点，那么删除椭圆和线
        if (selectedPoint) {
          viewer.entities.remove(ellipseEntity);
          viewer.entities.remove(lineEntity);
          selectedPoint = null;
        }
      }
    }
  }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
  handler.setInputAction((movement) => {
    const pickedObject = viewer.scene.pick(movement.position);
    if (!pickedObject) {
      return
    }
    if (!ellipseEntity) {
      return
    }
    if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && ellipseEntity.id == pickedObject.id.id) {
      // 开始编辑
      isEditing = true;
      // 保存被选中的面
      selectedPolygon = pickedObject.id;
      // // 保存面的原始位置
      // originalPosition = selectedPolygon.position.getValue(Cesium.JulianDate.now());
    }
  }, Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK);

  handler.setInputAction((movement) => {
    if (isEditing) {
      // 计算鼠标移动的距离
      const ray = viewer.camera.getPickRay(movement.endPosition);
      const cartesian = viewer.scene.globe.pick(ray, viewer.scene);
      if (cartesian) {
        // 获取选中点的原始高度
        selectedPolygon.position = cartesian;
        const position = selectedPoint.position.getValue(Cesium.JulianDate.now());
        const newCartographic = Cesium.Cartographic.fromCartesian(cartesian);
        const positionCartographic = Cesium.Cartographic.fromCartesian(position);
        const longitude = Cesium.Math.toDegrees(positionCartographic.longitude);
        const latitude = Cesium.Math.toDegrees(positionCartographic.latitude);

        const positionHeight = positionCartographic.height;
        // 使用原始高度创建新的位置
        const newPointPosition = Cesium.Cartesian3.fromRadians(newCartographic.longitude, newCartographic.latitude, positionHeight);
        selectedPoint.position = newPointPosition;
        let index
        for (let i = 0; i < wayPonintsDataConfig.wayPointsEntityId.length; i++) {
          const element = wayPonintsDataConfig.wayPointsEntityId[i];
          if (element == selectedPoint.id) {
            index = i
            break
          }
        }
        wayPonintsDataConfig.wps[index].longitude = longitude.toFixed(7)
        wayPonintsDataConfig.wps[index].latitude = latitude.toFixed(7)
        wayPonintsDataConfig.wps[index].height = positionHeight
        wayPonintsDataConfig.wps[index].wpsCore[0] = longitude
        wayPonintsDataConfig.wps[index].wpsCore[1] = latitude
        wayPonintsDataConfig.wps[index].wpsCore[2] = positionHeight
        // 更新 Polyline 的位置
        let polylinePositions = new Cesium.CallbackProperty(() => {
          return [Cesium.Cartesian3.fromRadians(newCartographic.longitude, newCartographic.latitude, 0), selectedPoint.position.getValue(Cesium.JulianDate.now())];
        }, false);
        lineEntity.polyline.positions = polylinePositions;
        // 仅更新经纬度而不更新高度
      }
    }
  }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);

  handler.setInputAction(() => {
    // 结束编辑
    isEditing = false;
  }, Cesium.ScreenSpaceEventType.RIGHT_CLICK);
}
//计算中心点
function calculatePolygonCenter (coordinates, viewer, type) {
  let totalX = 0;
  let totalY = 0;
  let totalZ = 0;
  let count = 0;
  coordinates.forEach(coord => {
    let cartesian = Cesium.Cartesian3.fromDegrees(coord[0], coord[1]);
    totalX += cartesian.x;
    totalY += cartesian.y;
    totalZ += cartesian.z;
    count++;
  });

  let center = new Cesium.Cartesian3(totalX / count, totalY / count, totalZ / count);
  let cartographicCenter = Cesium.Cartographic.fromCartesian(center);
  let longitude = Cesium.Math.toDegrees(cartographicCenter.longitude);
  let latitude = Cesium.Math.toDegrees(cartographicCenter.latitude);
  // pois.value.isShowClearPOI = true
  let destination = Cesium.Cartesian3.fromDegrees(longitude, latitude, 1000);
  if (type != 1) {
    viewer.camera.flyTo({
      destination: destination,
      orientation: {
        roll: 0.0
      },
      duration: 2
    });
    // viewer.scene.render()
  }
  pois.value.poiPoint = [longitude, latitude];
  pois.value.longitude = longitude
  pois.value.latitude = latitude
  pois.value.height = 15.2
  return [longitude, latitude];
}
//  let polygonEntity
let viewers
//  let pointsEntities = [];
let checkPolygenIndex
//绘制导入的geoJson的图形
const drawGeoJson = (viewer, type, poisData) => {
  // pointsEntities = []
  poisData.pointsEntitiesID = []
  viewers = viewer
  viewer.cesiumWidget.screenSpaceEventHandler.removeInputAction(
    Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK
  );

  switch (type) {
    case "MultiPoint":
      //因为当前的geojson数据不符合标准所以循环的数组进行添加点位
      let pointList = poisData.poiGeoJSON.features[0].geometry.coordinates[0]
      for (const iterator of pointList) {
        let pos = Cesium.Cartesian3.fromDegrees(iterator[0], iterator[1]);
        let pointEntity = viewer.entities.add({
          position: pos,
          name: 'point',
          point: {
            pixelSize: 8,
            color: Cesium.Color.RED,
            disableDepthTestDistance: Number.POSITIVE_INFINITY
          }
        })
      }
      break;
    case 'Polygon':
      let polygenCopy = poisData.poiGeoJSON.features[0].geometry.coordinates[0]
      if (polygenCopy[0][0] == polygenCopy[polygenCopy.length - 1][0] && polygenCopy[0][1] == polygenCopy[polygenCopy.length - 1][1]) {
        polygenCopy.splice(-1, 1); // 从数组倒数第一个位置开始删除一个元素
      }
      // 处理面
      let polygonEntity = viewer.entities.add({
        polygon: {
          hierarchy: Cesium.Cartesian3.fromDegreesArray(polygenCopy.flat()),
          material: Cesium.Color.RED.withAlpha(0.4) // 你可以自定义颜色和透明度
        }
      });
      poisData.polygonEntityID = polygonEntity.id
      // 在每个顶点绘制点
      // 用于编辑模式的标志
      let isEditing = false;
      let editablePoint = null
      let selectedEntity = null;
      polygenCopy.forEach((coord, index) => {
        const pointEntity = viewer.entities.add({
          position: Cesium.Cartesian3.fromDegrees(coord[0], coord[1]),
          point: {
            pixelSize: 10,
            color: Cesium.Color.YELLOW,
            outlineColor: Cesium.Color.BLACK,
            outlineWidth: 2,
            disableDepthTestDistance: Number.POSITIVE_INFINITY,
          },
          vertexIndex: index // 添加一个标识符
        });
        // 存储顶点实体，用于后续编辑
        poisData.pointsEntitiesID.push(pointEntity.id)
        // pointsEntities.push(pointEntity);
      });
      // 添加点击事件
      const handler = new Cesium.ScreenSpaceEventHandler(viewer.scene.canvas);
      handler.setInputAction((click) => {
        const pickedObject = viewer.scene.pick(click.position);
        if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && pickedObject.id.vertexIndex !== undefined) {
          editablePoint = pickedObject.id; // 设置当前可编辑的顶点
          // 获取选中点的 Cartesian3 坐标
          const cartesianPosition = editablePoint.position.getValue(viewer.clock.currentTime);
          // 将 Cartesian3 坐标转换为 Cartographic
          const cartographicPosition = Cesium.Cartographic.fromCartesian(cartesianPosition);
          // 将弧度转换为度
          const longitude = Cesium.Math.toDegrees(cartographicPosition.longitude);
          const latitude = Cesium.Math.toDegrees(cartographicPosition.latitude);
          // 设置经纬度到 Vue 组件的数据中
          poisData.pointLon = longitude.toFixed(7);
          poisData.pointLat = latitude.toFixed(7);
          poisData.pointHei = 0;
          for (let index = 0; index < polygenCopy.length; index++) {
            const element = polygenCopy[index];
            if (Number(element[0]).toFixed(7) == poisData.pointLon && Number(element[1]).toFixed(7) == poisData.pointLat) {
              checkPolygenIndex = index
              break
            }
          }
          message.success('双击左键开始编辑！')
          isCheckPolygenPoint.value = true
        } else {
          isCheckPolygenPoint.value = false
        }
      }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
      //双击编辑
      handler.setInputAction((click) => {
        let pickedObject = viewer.scene.pick(click.position);
        if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id)) {
          let entity = pickedObject.id;
          if (entity.vertexIndex !== undefined) {
            isEditing = true;
            message.success('点击右键结束绘制！')
            selectedEntity = entity;
          }
        }
      }, Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK);
      //移动位置绘制新的多边形
      handler.setInputAction((movement) => {
        if (isEditing && selectedEntity) {
          let cartesian = viewer.camera.pickEllipsoid(movement.endPosition, viewer.scene.globe.ellipsoid);
          if (cartesian) {
            selectedEntity.position = cartesian;
            // 更新多边形的顶点位置
            let vertexIndex = selectedEntity.vertexIndex;
            let cartographic = Cesium.Cartographic.fromCartesian(cartesian);
            let longitude = Cesium.Math.toDegrees(cartographic.longitude).toFixed(7);
            let latitude = Cesium.Math.toDegrees(cartographic.latitude).toFixed(7);
            polygenCopy[vertexIndex] = [longitude, latitude];

            // 重新绘制多边形以更新其位置

            viewer.entities.removeById(poisData.polygonEntityID); // 先移除原有多边形
            let polygonEntity = viewer.entities.add({ // 重新添加多边形
              polygon: {
                hierarchy: Cesium.Cartesian3.fromDegreesArray(polygenCopy.flat()),
                material: Cesium.Color.RED.withAlpha(0.4)
              }
            });
            poisData.polygonEntityID = polygonEntity.id
          }
        }
      }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);
      //右键结束编辑
      handler.setInputAction(() => {
        if (isEditing) {
          // 结束编辑模式
          isEditing = false;
          editablePoint = null;
          selectedEntity = null
          calculatePolygonCenter(polygenCopy, viewer, 1)
          // 这里可以添加结束编辑时的逻辑
        }
      }, Cesium.ScreenSpaceEventType.RIGHT_CLICK);
      calculatePolygonCenter(polygenCopy, viewer)
      break;
    default:
  }
}

//回显POI点
const reloadPoiPoint = (viewer) => {
  viewers = viewer
  // 循环agentConfigArray[0].children[6].children，要回显出其中所有的点或者多边形
  for (const iterator of agentConfigArray[0].children[6].children) {
    if (iterator.parameters.poiGeoJSON.features) {
      if (iterator.parameters.poiGeoJSON.features.length > 0) {
        drawGeoJson(viewer, iterator.parameters.poiGeoJSON.features[0].geometry.type, iterator.parameters)
      } else {
        poiPointDrawEdit(viewer, iterator.parameters)
      }
    } else {
      poiPointDrawEdit(viewer, iterator.parameters)
    }
  }
}

//回显poi点和拖拽的逻辑
const poiPointDrawEdit = (viewer, poisData) => {
  if (poisData.poiPoint.length > 0) {

    viewer.cesiumWidget.screenSpaceEventHandler.removeInputAction(
      Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK
    );
    let color
    if (selectedKeys.value[0] == poisData.poiKey) {
      color = Cesium.Color.RED
    } else {
      color = Cesium.Color.BLUE
    }
    let wayPointsEntity
    if (poisData.poiDirection < 0) {
      wayPointsEntity = viewer.entities.add({
        position: Cesium.Cartesian3.fromDegrees(poisData.poiPoint[0], poisData.poiPoint[1], poisData.poiPoint[2]),
        point: {
          pixelSize: 8,
          color: color,
        },
        label: { // 添加标签
          text: poisData.poiName, // 文字内容
          show: true, // 是否显示
          font: '20px sans-serif', // 字体和大小
          fillColor: Cesium.Color.WHITE, // 文字颜色
          outlineColor: Cesium.Color.BLACK, // 文字轮廓颜色
          outlineWidth: 2, // 文字轮廓宽度
          style: Cesium.LabelStyle.FILL_AND_OUTLINE, // 文字样式
          verticalOrigin: Cesium.VerticalOrigin.BOTTOM, // 垂直对齐方式
          pixelOffset: new Cesium.Cartesian2(0, -20) // 偏移量，使标签显示在模型的上方
        }
      })
    } else {
      let modelMatrix = Cesium.Transforms.headingPitchRollToFixedFrame(
        Cesium.Cartesian3.fromDegrees(poisData.poiPoint[0], poisData.poiPoint[1], poisData.poiPoint[2]),
        new Cesium.HeadingPitchRoll(0, 0, 0)
      );
      wayPointsEntity = viewer.entities.add({
        position: Cesium.Cartesian3.fromDegrees(poisData.poiPoint[0], poisData.poiPoint[1], poisData.poiPoint[2]),
        model: {
          uri: '/img/arrow.glb', // 你的箭头模型的路径
          modelMatrix: modelMatrix,
          color: color, // 设置模型颜色
          scale: 1.0, // 初始大小
          minimumPixelSize: 10,
        },
        label: { // 添加标签
          text: poisData.poiName, // 文字内容
          show: true, // 是否显示
          font: '20px sans-serif', // 字体和大小
          fillColor: Cesium.Color.WHITE, // 文字颜色
          outlineColor: Cesium.Color.BLACK, // 文字轮廓颜色
          outlineWidth: 2, // 文字轮廓宽度
          style: Cesium.LabelStyle.FILL_AND_OUTLINE, // 文字样式
          verticalOrigin: Cesium.VerticalOrigin.BOTTOM, // 垂直对齐方式
          pixelOffset: new Cesium.Cartesian2(0, -20) // 偏移量，使标签显示在模型的上方
        }
      });
      let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(poisData.poiDirection), 0, 0);
      let orientation = Cesium.Transforms.headingPitchRollQuaternion(Cesium.Cartesian3.fromDegrees(poisData.poiPoint[0], poisData.poiPoint[1], poisData.poiPoint[2]), hpr);
      //   // 设置模型的朝向
      wayPointsEntity.orientation = orientation;
    }
    poiLabels.value.push(wayPointsEntity.label)
    //把添加的实体存储到pois中
    poisData.wayPointsEntityId = wayPointsEntity.id
    let point = poisData.poiPoint; // 假设你想要移动到数组的第一个点
    poisData.isShowClearPOI = true
    let destination = Cesium.Cartesian3.fromDegrees(point[0], point[1], 1000);
    viewer.camera.flyTo({
      destination: destination,
      orientation: {
        roll: 0.0
      },
      duration: 2
    });
    // viewer.scene.render()
    editReviewDrage(viewer)
  }
}

//地图双击编辑和单击的拖拽实体事件
const editReviewDrage = (viewer) => {
  let isDragging = false;
  let draggedEntity = null;
  let wayId
  // 点击开始编辑
  viewer.screenSpaceEventHandler.setInputAction((movement) => {
    const pickedObject = viewer.scene.pick(movement.position);
    if (!pickedObject) {
      return
    }
    for (const iterator of agentConfigArray[0].children[6].children) {
      if (iterator.parameters.wayPointsEntityId == pickedObject.id.id) {
        findTreePOis(agentConfigArray[0].children, iterator.key, iterator.title)
        wayId = iterator.parameters.wayPointsEntityId
        pois.value = iterator.parameters
        isOODAofAxns.value = 8
        let entity = viewer.entities.getById(wayId)
        if (iterator.parameters.poiDirection < 0) {
          entity.point.color = Cesium.Color.RED;
        } else {
          entity.model.color = Cesium.Color.RED;
        }
        selectedKeys.value = [iterator.key]
        forLoopAgenPoiChangeColor(agentConfigArray[0].children[6].children)
        break
      }
    }
  }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
  // 双击开始拖拽
  viewer.screenSpaceEventHandler.setInputAction((movement) => {
    const pickedObject = viewer.scene.pick(movement.position);
    if (!pois.value.wayPointsEntityId) {
      for (const iterator of agentConfigArray[0].children[6].children) {
        if (iterator.parameters.wayPointsEntityId == pickedObject.id.id) {
          wayId = iterator.parameters.wayPointsEntityId
          break
        }
      }
    } else {
      wayId = pois.value.wayPointsEntityId
    }
    if (Cesium.defined(pickedObject) && pickedObject.id.id === wayId) {
      draggedEntity = pickedObject.id;
      isDragging = true;
      message.success('点击右键结束绘制！')
    }
  }, Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK);
  // 拖拽过程中更新位置
  viewer.screenSpaceEventHandler.setInputAction((movement) => {
    if (isDragging && draggedEntity) {
      const ray = viewer.camera.getPickRay(movement.endPosition);
      const cartesian = viewer.scene.globe.pick(ray, viewer.scene);
      if (cartesian) {
        draggedEntity.position = cartesian;
      }
    }
  }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);
  // 右击结束拖拽
  viewer.screenSpaceEventHandler.setInputAction(() => {
    if (isDragging) {
      isDragging = false;
      // 获取拖拽结束时点的位置（Cartesian3 坐标）
      const cartesian = draggedEntity.position.getValue(Cesium.JulianDate.now());
      // 将 Cartesian3 坐标转换为地理坐标（Cartographic）
      const cartographic = Cesium.Cartographic.fromCartesian(cartesian);
      const longitude = Cesium.Math.toDegrees(cartographic.longitude);
      const latitude = Cesium.Math.toDegrees(cartographic.latitude);
      const height = Cesium.Math.toDegrees(cartographic.height);
      // 更新 pois.value 对象
      pois.value.latitude = latitude.toFixed(7);
      pois.value.longitude = longitude.toFixed(7);
      pois.value.height = pois.value.height
      pois.value.poiPoint = [pois.value.longitude, pois.value.latitude, pois.value.height]
      draggedEntity = null;
    }
  }, Cesium.ScreenSpaceEventType.RIGHT_CLICK);
}

//子组件地图创建
const initMapViewer = (viewer, type) => {
  wayPointViewer = viewer
  viewers = viewer
  if (type == 'wayPoint') {
    wayPointReload(viewer)
  } else if (type == 'poi') {
    reloadPoiPoint(viewer)
  } else {
    drawGeoJson(viewer, type, pois.value)
  }
}

const poiLabels = ref([])
//地图组件绘制完成后传递的经纬度值
const wayPointsLineData = (lineData, pointsE, lineE, viewer) => {
  viewers = viewer
  if (pointsE.length > 0) {
    wayPonintsDataConfig.wayPointsEntityId = []
    for (const itemPoint of pointsE) {
      wayPonintsDataConfig.wayPointsEntityId.push(itemPoint.id)
    }
  }
  if (lineE) {
    wayPonintsDataConfig.wayLineEntityID = lineE.id
  }

  if (lineData.line.length > 0) {
    for (const lineItem of lineData.line[0].positions) {
      wayPonintsDataConfig.wps.push({
        "wpsCore": lineItem,
        "pitch": 0,
        "roll": 0,
        "speed": 0,
        "useExt": 0,
        "yaw": 0,
        "yawEx": 0
      })
    }
    for (let index = 0; index < wayPonintsDataConfig.wps.length; index++) {
      const element = wayPonintsDataConfig.wps[index];
      element.longitude = element.wpsCore[0].toFixed(7)
      element.latitude = element.wpsCore[1].toFixed(7)
      element.height = element.wpsCore[2]
      element.pointReferenceHei = 1
      if (index == 0) {
        element.number = 0
      } else {
        element.number = wayPonintsDataConfig.wps[index - 1].number + 10
      }
    }
    canvasAddModel()
    forLoopAgenWayPointChangeColor(agentConfigArray[0].children[5].children)

  } else if (lineData.point.length > 0) {
    //如果现在选中的是POI
    if(isOODAofAxns.value === 8) {
      canvasPoiFunc(lineData, pointsE, viewer)
    }else{
      
    }
  }
  wayPointsIndex.value = null
}

//绘制结束后的回调函数
const canvasPoiFunc = (lineData, pointsE, viewer, num) => {
  let isDragging = false;
  let draggedEntity = null;
  poiLabels.value.push(pointsE.label)
  if (!num) {
    pois.value.longitude = lineData.point[lineData.point.length - 1].position[0].toFixed(7);
    pois.value.latitude = lineData.point[lineData.point.length - 1].position[1].toFixed(7);
    pois.value.height = 15.2   //暂时默认设置为15.2,pois.value.poiPoint[2]
    pois.value.wayPointsEntityId = pointsE.id
  } else {
    pois.value.wayPointsEntityId = pointsE
  }
  pois.value.poiPoint = []
  pois.value.poiPoint[0] = Number(pois.value.longitude)
  pois.value.poiPoint[1] = Number(pois.value.latitude)
  pois.value.poiPoint[2] = pois.value.height
  editReviewDrage(viewer)
  forLoopAgenPoiChangeColor(agentConfigArray[0].children[6].children)
}

//改变名称
const changTreeNodeName = (name) => {
  agentConfigArray[0].title = name
}

const handleChange = () => {

}

function randomString (length) {
  const chars = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789';
  let result = '';
  for (let i = 0; i < length; i++) {
    result += chars.charAt(Math.floor(Math.random() * chars.length));
  }
  return result;
}

//右键添加动作/OODA/参数变量
const onContextMenuClick = async (treeKey, menuKey) => {
  if (treeKey == '9-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        agentAxnsConfig = reactive({
          scriptId: "",
          axnKeyword: "",
          axnName: "",
          axnNameI18n: "",
          i18nLabels: [],
          axnIcon: "",
          vardefs: [],
          scriptLang: 0,
          axnVersion: 1,
          axnActivated: true,
          actionTypeOODA: '',
          axnRunningPlan: 0,
          axnAsync: false,
          axnRunningConds: [
            "return true;"
          ],
          axnScript: [],
          axnScriptList: "var modsigsrch := smd_select_with(fldid, FMD_WKMD_SEARCH);smd_operate_orient(fldid, modsigsrch , pitch, azimuth, FMD_WKMD_SEARCH);",
          axnViewDetails: [{
            "axnViewName": "",
            "axnViewKeyword": ""
          }],
          scriptTalk: []
        })
        let key = element.key + '-' + new Date().getTime();
        let name = '动作' + randomString(4)
        agentAxnsConfig.axnName = name
        let pushData = {
          key: key,
          title: agentAxnsConfig.axnName,
          parameters: agentAxnsConfig
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 1
        selectedKeys.value = [key];
        // configTitle.value = '动作配置'
        selectAxnsKey.value = key
        expandedKeys.value.push(element.key)
        break
      }
    }
  } else if (treeKey == '4-1') {
    // message.info('选择下方感知范围卡片进行拖动!')
    showAddPerception.value = true
  } else if (treeKey == '13-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        // refFrameEnginesSummary : [],
        commStackConfig.value = {
          // commStackKey: "",
          physics: {
            emgwpty: 0,
            sndwpty: 0,
            frqmean: 0,
            frqvarn: 0,
            frqdist: null,
            frqdistcfg: "{}",
            wavescale: 0,
            frqusage: 1,
            wavesndrcv: 0,
            silencegap: 0,
            pwr_watts: 0,
            ppgt_mdl: 0,
            gaingraph: 0,
          },
          usage: "",
          refFrameMappings: [],
          bindActions: [],
          comStackLayers: [],
          layerMetrics: {}
        }
        let key = element.key + '-' + new Date().getTime();
        let name = '协议'
        commStackConfig.value.axnName = name
        selectAxnsKey.value = key
        let pushData = {
          key: key,
          title: commStackConfig.value.axnName,
          parameters: commStackConfig.value
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 15
        expandedKeys.value.push(element.key)
        break

      }
    }
  } else if (treeKey == '15-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        tsmarksConfig.value = {
          tsmarkKeyword: "",
          tsmarkGeojson: "",
          tsmarkName: "",
          tsmarkNameI18n: "",
          tsmarkTalk: ""
        }
        let key = element.key + '-' + new Date().getTime();
        let name = '时空标注' + randomString(4)
        tsmarksConfig.value.tsmarkName = name
        let pushData = {
          key: key,
          title: tsmarksConfig.value.tsmarkName,
          parameters: tsmarksConfig.value
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 17
        selectAxnsKey.value = key
        selectedKeys.value = [key]
        expandedKeys.value.push(element.key)
        break
      }
    }
  } else if (treeKey == '11-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        treeConfig.value = ({
          btActivated: true,
          btKey: "",
          btName: "",
          btNameI18n: "",
          btndRootKey: "",
          btnds: [],
          btndsList: {
            btndName: "",
            btndNameI18n: "",
            btndPath: "",
            btndType: 0,
            btndAxns: [
              {
                btndAxnKey: "",
                btndAxnInputObject: ""
              }
            ],
            btndScriptActivated: false,
            btndScript: [],
            btndScriptList: ''
          }
        })
        // treeBbtndsByIdVis.value = true //初始为true,显示
        // BehaviorTreeData.value[0] = {
        //   title: treeConfig.value.btName,
        //   key: treeConfig.value.btKey
        // };
        let key = element.key + '-' + new Date().getTime();
        let name = '行为树' +  randomString(4)
        treeConfig.value.btName = name
        let pushData = {
          key: key,
          title: treeConfig.value.btName,
          parameters: treeConfig.value
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 13
        // configTitle.value = '动作配置'
        selectAxnsKey.value = key
        // console.log(element.children)
        // selectedKeys.value = [key]
        expandedKeys.value.push(element.key)
        break
      }
    }
  } else if (treeKey == '10-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        oodaConfig = reactive({
          // scriptId: "",
          scriptLang: 0,
          oodaVersion: 1,
          oodaActivated: true,
          oodaUsageFilter: 1,
          oodaScript: [],
          oodaScriptList: ''
        })
        let key = element.key + '-' + new Date().getTime();
        let name = '感知行为' +  randomString(4)
        oodaConfig.oodaName = name
        let pushData = {
          key: key,
          title: oodaConfig.oodaName,
          parameters: oodaConfig
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 2
        selectAxnsKey.value = key
        selectedKeys.value = [key]
        expandedKeys.value.push(element.key)
        break
      }
    }
  } else if (treeKey == '8-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        vardefsConfig = ref({
          varKeyword: "",
          varName: "",
          varNameI18n: "",
          i18nLabels: [
            {
              "uuid": "",
              "transtgt": ""
            }
          ],
          varType: null,
          stdCode: "",
          varUnit: "",
          varSchema: "",
          varDecoratorSettings: '{}',
          varDecorator: '',
          varDefault: []
        })
        let key = element.key + '-' +new Date().getTime();
        let name = '参数' +  randomString(4)
        vardefsConfig.value.varName = name
        let pushData = {
          key: key,
          title: vardefsConfig.value.varName,
          parameters: vardefsConfig.value
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 7
        selectAxnsKey.value = key
        selectedKeys.value = [key]
        expandedKeys.value.push(element.key)
        break
      }
    }
  } else if (treeKey == '12-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        doctrineFormData.value = {
          "doctActions": [
            {
              "handlingAgentFileters": [],
              "handlingAgentSelectorVer": "",
              "handlingAgentSelector": [],
              "handlingAgentActions": []
            }
          ],
          "doctKeyword": "",
          "doctName": "",
          "doctNameI18n": "",
          "doctOwnerAgentId": "",
          doctSignature: '',
          "doctRangeCondition": {
            "rangeExpression": "",
            "rangeHigherLimit": 0,
            "rangeLowerLimit": 0
          },
          "doctTargetCgntvEMSigFeats": [],
          "doctTargetCgntvSWSigFeats": [],
          "doctTargetCgntvIFFs": [],
          "doctTimeCondition": [],
          "i18n": {}
        }
        let key = element.key + '-' + new Date().getTime();
        let name = '条令' +  randomString(4)
        doctrineFormData.value.doctName = name
        let pushData = {
          key: key,
          title: doctrineFormData.value.doctName,
          parameters: doctrineFormData.value
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 14
        selectAxnsKey.value = key
        selectedKeys.value = [key]
        expandedKeys.value.push(element.key)
        break
      }
    }
  } else if (treeKey == '6-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        let key = element.key + '-' + new Date().getTime();
        let name = 'POI' +  randomString(4)
        if (selectedKeys.value.length > 0) {
          findTreePOis(agentConfigArray[0].children, key, name, pois.value)
        } else {
          pois.value = {
            poiKey: '',
            poiKeyword: '',
            poiName: '',
            poiNameI18n: '',
            poiFrame: 0,
            poiLabels: [],
            poiGeoJSON: {},
            isPoiDirection: false,
            poiDirection: -1,
            isShowClearPOI: false,
            poiPoint: [],
            latitude: '',
            longitude: '',
            height: 15.2,
            wayPointsEntityId: "",
            pointsEntitiesID: [],
            polygonEntityID: '',
            poiVarDefs: [],
          }
        }
        pois.value.poiName = name
        let pushData = {
          key: key,
          title: pois.value.poiName,
          parameters: pois.value
        }
        element.children.push(pushData)
        isOODAofAxns.value = 8
        itemMap.set(key, pushData);
        // configTitle.value = 'POI配置'
        selectAxnsKey.value = key
        selectedKeys.value = [key]
        expandedKeys.value.push(element.key)
        break
      }
    }
  } else if (treeKey == '9-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        pois.value = {
          fenceKeyword: "string",
          fenceKey: "string",
          fenceFrame: "string",
          fencePoints: [],
          fenceName: [],
          fenceNameI18n: "string",
        }
        let key = element.key + '-' + new Date().getTime();
        let name = 'POI' +  randomString(4)
        pois.value.poiName = name
        let pushData = {
          key: key,
          title: pois.value.poiName,
          parameters: pois.value
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 8
        selectAxnsKey.value = key
        selectedKeys.value = [key]
        expandedKeys.value.push(element.key)
        break
      }
    }
  } else if (treeKey == '5-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        let key = element.key + '-' +new Date().getTime();
        let name = '任务路径' +  randomString(4)
        if (wayPonintsDataConfig.modelEntity) {
          viewers.entities.removeById(wayPonintsDataConfig.modelEntity);
          wayPonintsDataConfig.modelEntity = null
        }
        if (selectedKeys.value.length > 0 && selectedKeys.value[0] != treeKey) {
          findTreeCopyData(agentConfigArray[0].children, key, name, wayPonintsDataConfig)
        } else {
          wayPonintsDataConfig = reactive({
            wpsUsage: '',
            wpsKeyword: '',
            wps: [],
            wpsFrame: 0,
            wpsGenFences: [],
            wpsGenPOIs: [],
            wpsGenTimeConsumed: 0,
            wayPointsEntityId: [],
            wayLineEntityID: '',
            wpsKey: "",
            wpsPathPlanner: "",
            wpsPathPlannerSettings: "{}",
            wpsTalk: [],
            pointNumber: ref(null),
            isCheckLinePoint: false,
            isShowClear: false,
          })
        }
        let pushData = {
          key: key,
          title: deepCopy(name),
          parameters: wayPonintsDataConfig
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 6
        selectAxnsKey.value = key
        selectedKeys.value = [key]
        expandedKeys.value.push(element.key)
        break
      }
    }
  } else if (treeKey == '1-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        let key = '1-1-' + element.children.length + 1
        let name = '子级实体' + randomString(4)
        if (selectedKeys.value.length > 0) {
          findTreeCopyData(agentConfigArray[0].children, key, name, subagents)
        } else {
          subagents = reactive({
            "asmKey": "",
            "asmName": "",
            "detachable": true,
            "attachable": true,
            "byAssembled": true,
            "asmNameI18n": "",
            "agentParent": route.query.agentKey,
            "agentChild": '',
            "childVolume": 0,
            "childVolumeOffsets": []
          })
        }
        subagents.asmName = deepCopy(name)
        let pushData = {
          key: key,
          children: [],
          title: subagents.asmName,
          parameters: subagents
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 10
        selectTreeNodeKey.value = key
        selectAxnsKey.value = key
        selectedKeys.value = [key]
        expandedKeys.value.push(element.key)
        break
      }
    }
    //设置保存不可用
    overSave.value = true
  } else if (treeKey == '3-1') {
    // 动力学
    showAddDynamics.value = true
  } else if (treeKey == '16-1') {
    //评估指标
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key == treeKey) {
        evalIndexesConfig.value = {
          "evalIndexName": "",
          "evalIndexNameI18n": "",
          "evalIndexKeyword": "",
          "evalIndexLabels": [],
          "evalIndexUnit": "",
          "evalIndexExpectedValue": "",
          "evalIndexType": "",
          "evalIndexScripts": [],
          "evalIndexTalks": []
        }
        let key = element.key + '-' + new Date().getTime();
        let name = '评估指标' +  randomString(4)
        evalIndexesConfig.value.evalIndexName = name
        let pushData = {
          key: key,
          title: evalIndexesConfig.value.evalIndexName,
          parameters: evalIndexesConfig.value
        }
        element.children.push(pushData)
        itemMap.set(key, pushData);
        isOODAofAxns.value = 19
        selectAxnsKey.value = key
        expandedKeys.value.push(element.key)
        break
      }
    }
  }
};
//生成唯一的偏移量的offsetKey
function generateUniqueKey () {
  return 'offset_' + Math.random().toString(36).substr(2) + Date.now().toString(36);
}
//重置表单数据
function resetForm (data) {
  for (let key in data) {
    if (data.hasOwnProperty(key)) {
      if (key == 'wps') {
        data[key] = []
      }
      if (Array.isArray(data[key])) {
        resetForm(data[key]);
      } else if (typeof data[key] === 'object') {
        resetForm(data[key]);
      } else {
        if (key == 'offsetKey') {
          data[key] = generateUniqueKey()
        } else if (key == 'agentParent') {
          data[key] = route.query.agentKey
        } else if (key == 'isShowClear') {
          data[key] = false
        } else if (key == 'detachable') {
          data[key] = true
        } else if (key == 'attachable') {
          data[key] = true
        } else if (key == 'byAssembled') {
          data[key] = true
        } else {
          data[key] = '';
        }
      }
    }
  }
}
//寻找上次选中的poi然后备份其中的参数，清空pois后再把值赋给上次选中的树节点中的参数
const findTreePOis = (data, indexKey, name) => {
  data.forEach(item => {
    if (item.key == selectedKeys.value[0]) {
      let copyPOi = deepCopy(item.parameters)
      if (item.key != '6-1' && item.parameters.wayPointsEntity) {
        copyPOi.wayPointsEntity = item.parameters.wayPointsEntity
      }
      // 修改 pois.value 的属性值
      pois.value.poiKey = '';
      pois.value.poiKeyword = '';
      pois.value.poiName = name;
      pois.value.poiNameI18n = '';
      pois.value.poiFrame = 0;
      pois.value.poiLabels = [];
      pois.value.poiGeoJSON = {};
      pois.value.isPoiDirection = false;
      pois.value.poiDirection = -1;
      pois.value.isShowClearPOI = false;
      pois.value.poiPoint = [];
      pois.value.wayPointsEntityId = '';
      pois.value.poiVarDefs = [];
      pois.value.latitude = '';
      pois.value.longitude = '';
      pois.value.height = 15.2;
      if (item.key != '6-1') {
        item.parameters = copyPOi
      }
    } else {
      if (item.children) {
        if (item.children.length > 0) {
          findTreePOis(item.children, indexKey, name)
        }
      }
    }
  })
}

//寻找上次选中的数据然后备份其中的参数，清空数据后再把值赋给上次选中的树节点中的参数
const findTreeCopyData = (data, indexKey, name, formData) => {
  data.forEach(item => {
    if (selectedKeys.value.length > 1) {
      for (const iterator of selectedKeys.value) {
        if (item.key == iterator) {
          let copyPOi = deepCopy(item.parameters)
          // 修改 pois.value 的属性值
          resetForm(formData)
          item.parameters = copyPOi
        } else {
          if (item.children) {
            if (item.children.length > 0) {
              findTreeCopyData(item.children, indexKey, name, formData)
            }
          }
        }
      }
    } else {
      if (item.key == selectedKeys.value[0]) {
        let copyPOi = deepCopy(item.parameters)
        // 修改 pois.value 的属性值
        resetForm(formData)
        item.parameters = copyPOi
      } else {
        if (item.children) {
          if (item.children.length > 0) {
            findTreeCopyData(item.children, indexKey, name, formData)
          }
        }
      }
    }
  })
}

//树节点拖拽
const onDrop = info => {
  // console.log(info);
  const dropKey = info.node.key;
  const dragKey = info.dragNode.key;
  const dropPos = info.node.pos.split('-');
  const dropPosition = info.dropPosition - Number(dropPos[dropPos.length - 1]);
  const loop = (data, key, callback) => {
    data.forEach((item, index) => {
      if (item.key === key) {
        return callback(item, index, data);
      }
      if (item.children) {
        return loop(item.children, key, callback);
      }
    });
  };
  const data = [...agentConfigArray];

  // Find dragObject
  let dragObj;
  loop(data, dragKey, (item, index, arr) => {
    arr.splice(index, 1);
    dragObj = item;
  });
  if (!info.dropToGap) {
    // Drop on the content
    loop(data, dropKey, item => {
      item.children = item.children || [];
      /// where to insert 示例添加到头部，可以是随意位置
      item.children.unshift(dragObj);
    });
  } else if ((info.node.children || []).length > 0 &&
    // Has children
    info.node.expanded &&
    // Is expanded
    dropPosition === 1 // On the bottom gap
  ) {
    loop(data, dropKey, item => {
      item.children = item.children || [];
      // where to insert 示例添加到头部，可以是随意位置
      item.children.unshift(dragObj);
    });
  } else {
    let ar = [];
    let i = 0;
    loop(data, dropKey, (_item, index, arr) => {
      ar = arr;
      i = index;
    });
    if (dropPosition === -1) {
      ar.splice(i, 0, dragObj);
    } else {
      ar.splice(i + 1, 0, dragObj);
    }
  }
  agentConfigArray = data;
};

// agent关键字限制
const validateInput3 = () => {
  let inputValue = agentConfig.agentKeyword;
  // 去除非法字符，只保留字母、数字和下划线
  inputValue = inputValue.replace(/[^a-zA-Z0-9_]/g, '');
  // 检查是否以字母开头
  if (/^[a-zA-Z]/.test(inputValue)) {
    agentConfig.agentKeyword = inputValue;
  } else {
    // 不是以字母开头，清空输入
    agentConfig.agentKeyword = '';
  }
}

//任务路径关键字限制
const validatewpsKeyword = () => {
  let inputValue = wayPonintsDataConfig.wpsKeyword;
  // 去除非法字符，只保留字母、数字和下划线
  inputValue = inputValue.replace(/[^a-zA-Z0-9_]/g, '');
  // 检查是否以字母开头
  if (/^[a-zA-Z]/.test(inputValue)) {
    wayPonintsDataConfig.wpsKeyword = inputValue;
  } else {
    // 不是以字母开头，清空输入
    wayPonintsDataConfig.wpsKeyword = '';
  }
}

//感知范围集合关键字限制
const validatefldmdkwd = () => {
  let inputValue = fldmdsConfig.value.fldmdkwd;
  // 去除非法字符，只保留字母、数字和下划线
  inputValue = inputValue.replace(/[^a-zA-Z0-9_]/g, '');
  // 检查是否以字母开头
  if (/^[a-zA-Z]/.test(inputValue)) {
    fldmdsConfig.value.fldmdkwd = inputValue;
  } else {
    // 不是以字母开头，清空输入
    fldmdsConfig.value.fldmdkwd = '';
  }
}

//POI关键字限制
const validatePOIKeyWord = () => {
  let inputValue = pois.value.poiKeyword;
  // 去除非法字符，只保留字母、数字和下划线
  inputValue = inputValue.replace(/[^a-zA-Z0-9_]/g, '');
  // 检查是否以字母开头
  if (/^[a-zA-Z]/.test(inputValue)) {
    pois.value.poiKeyword = inputValue;
  } else {
    // 不是以字母开头，清空输入
    pois.value.poiKeyword = '';
  }
}

const findDataByKey = (dataArray, searchKey) => {
  for (const item of dataArray) {
    if (item.key === searchKey) {
      return item;
    }

    if (item.children) {
      const foundInChildren = findDataByKey(item.children, searchKey);
      if (foundInChildren) {
        return foundInChildren;
      }
    }
  }
  return null; // 返回 null 表示未找到匹配的对象
}
//点击改变传感器朝向
const changeRotate = (num) => {
  const rotateData = findDataByKey(agentConfigArray[0].children, selectedKeys.value[0])
  if (num == 1) {
    rotateData.agentData.rotation.y = -Math.PI / 2
  } else if (num == 2) {
    rotateData.agentData.rotation.y = Math.PI / 2
  } else {
    rotateData.agentData.rotation.y = 0
  }
}

let saveSelectedName
//点击保存Agent数据
const saveComData = (value) => {
  if (!agentConfig) {
    message.error('请先填写Agent的相关的配置！')
    return
  } else {
    if (agentConfig.agentKeyword == '' || agentConfig.agentNameI18n == '' || agentConfig.agentName == '') {
      message.error('请先填写Agent的相关的配置！')
      return
    }
  }
  let agentCopy = deepCopy(agentConfig)
  for (const jetd of agentCopy.agentJetdsCodes) {
    let codeVal = ''
    for (const jetdCode of jetd.agentJetdsCode) {
      codeVal += jetdCode
    }
    jetd.agentJetdsCode = codeVal
  }
  if (!addAgentKey) {
    delete agentCopy.agentKey
  }
  agentCopy.agentUsageLabel = []
  agentCopy.axns = []
  //参数编辑的参数
  agentCopy.vardefs = []
  agentCopy.pois = []
  agentCopy.fences = []
  agentCopy.waypoints = []
  agentCopy.subagents = []
  agentCopy.bts = []
  agentCopy.commStackConfig.commStacks = []
  let copyAgentCongih = deepCopy(agentConfigArray[0].children)
  for (const iterator of copyAgentCongih) {
    if (iterator.key == '9-1') {
      for (const item of iterator.children) {
        if (item.parameters.scriptId == '') {
          delete item.parameters.scriptId
        }
        if (item.parameters.varSchema == '') {
          item.parameters.varSchema = {}
        } //vardefs
        if (item.parameters.vardefs) {
          item.parameters.vardefs.map(e => {
            if (typeof e.varDecoratorSettings === 'string') {
              if (e.varDecoratorSettings) {
                e.varDecoratorSettings = JSON.parse(e.varDecoratorSettings)
              }
            }
          })
        }
        if (item.parameters.axnScriptList) {
          item.parameters.axnScript = item.parameters.axnScriptList.split("\n")
        }
        console.log(item.parameters)
        agentCopy.axns.push({ ...item.parameters })
      }
    } else if (iterator.key == '11-1') {//行为树保存数据
      // if (treeConfig.value.btKey) { agentCopy.bts.push({ ...treeConfig.value }) }
      for (const item of iterator.children) {
        agentCopy.bts.push({ ...item.parameters })
      }
    } else if (iterator.key == '8-1') {
      for (const item of iterator.children) {
        if (!item.parameters.varDecoratorSettings) {
          item.parameters.varDecoratorSettings = {}; // 如果不存在，创建一个空对象
        } else if (typeof item.parameters.varDecoratorSettings === 'string') {
          item.parameters.varDecoratorSettings = JSON.parse(item.parameters.varDecoratorSettings); // 如果是字符串，解析为对象
        }
        if (item.parameters.varSchema == '') {
          item.parameters.varSchema = {}
        } else {
          //判断是否是字符串
          if (typeof item.parameters.varSchema === 'string') {
            item.parameters.varSchema = JSON.parse(item.parameters.varSchema)
          }
        }
        // item.parameters.varSig = item.parameters.varKeyword
        agentCopy.vardefs.push({ ...item.parameters })
      }
    } else if (iterator.key == '5-1') {
      for (const item of iterator.children) {
        if (item.parameters.wpsKeyword == '') {
          message.error('请填写任务路径关键字！')
          return
        }
        if (!item.parameters.wpsPathPlannerSettings) {
          item.parameters.wpsPathPlannerSettings = {}
        } else {
          item.parameters.wpsPathPlannerSettings = JSON.parse(item.parameters.wpsPathPlannerSettings)
        }
        if (item.parameters.wps.length == 0) {
          message.error('请选择任务路径位置！')
          return
        }
        if (item.parameters.wpsKey == '') {
          delete item.parameters.wpsKey
        }
        delete item.parameters.pointHei
        delete item.parameters.pointLat
        delete item.parameters.pointLon
        delete item.parameters.pointNumber
        delete item.parameters.pointReferenceHei
        for (const wpsI of item.parameters.wps) {
          wpsI.wpsCore = [Number(wpsI.longitude), Number(wpsI.latitude), Number(wpsI.height), wpsI.pointReferenceHei, wpsI.number]
        }
        item.parameters.wpsTalk = []
        item.parameters.wpsGenFences = []
        agentCopy.waypoints.push({ ...item.parameters })
      }
    } else if (iterator.key == '1-1') {
      for (const item of iterator.children) {
        let offsetList = []
        if (item.parameters.asmKey == '') {
          delete item.parameters.asmKey
        }
        for (const itChildren of item.children) {
          if (itChildren) {
            delete itChildren.parameters.entityUUID
            offsetList.push({ ...itChildren.parameters })
          }
        }
        item.parameters.childVolumeOffsets = offsetList
        if (item.parameters.agentChild == null || item.parameters.agentParent == null) {
          message.error('组装关系子级不可为空！');
          return; // Stop further execution if validation fails
        }

        if (item.parameters.childVolume <= 0) {
          message.error('子项实例数量必须大于0！');
          return; // Stop further execution if validation fails
        }
        agentCopy.subagents.push({ ...item.parameters })
      }
    } else if (iterator.key == '6-1') {
      for (let poiI = 0; poiI < iterator.children.length; poiI++) {
        const item = iterator.children[poiI];
        // }
        // for (const item of iterator.children) {
        //如果
        if (selectedKeys.value[0] == item.key) {
          saveSelectedName = poiI
        }
        // console.log(item,'poi')
        // console.log(item.parameters,'poi.parameters')
        if (item.parameters.poiPoint.length == 0 && !item.parameters.poiGeoJSON.features) {
          message.error('请设置poi兴趣点的位置！')
          return
        }
        if (item.parameters.poiName == '') {
          message.error('请填写poi名称！')
          return
        }
        item.parameters.poiKeyword = item.parameters.poiName
        item.parameters.poiNameI18n = item.parameters.poiName
        delete item.parameters.wayPointsEntityId
        for (const poiV of item.parameters.poiVarDefs) {
          if (poiV.varSchema == '') {
            poiV.varSchema = {}
          } else {
            poiV.varSchema = JSON.parse(poiV.varSchema)
          }
          if (!poiV.varDecoratorSettings) {
            poiV.varDecoratorSettings = {}
          } else {
            poiV.varDecoratorSettings = JSON.parse(poiV.varDecoratorSettings)
          }
        }
        if (item.parameters.poiKey == '') {
          delete item.parameters.poiKey
        }
        // if (item.parameters.poiGeoJSON.features) {
        //   if (item.parameters.poiGeoJSON.features.length > 0) {
        //     item.parameters.poiGeoJSON.features[0].geometry.coordinates[0].push(item.parameters.poiGeoJSON.features[0].geometry.coordinates[0])
        //   }
        // }
        //暂时删除标签
        // item.parameters.poiLabels = [item.parameters.poiLabels]
        agentCopy.pois.push({ ...item.parameters })
      }
    } else if (iterator.key == '13-1') {
      //通信协议栈
      for (const item of iterator.children) {
        agentCopy.commStackConfig.commStacks.push({ ...item.parameters })
      }
    }
  }
  //感知范围
    let fldmds = []
    for (let fldI = 0; fldI < agentConfigArray[0].children[3].children.length; fldI++) {
      const fldItem = agentConfigArray[0].children[3].children[fldI];
      if(!fldItem.fieldData.fldmdkwd) {
        message.error('请填写感知范围集合关键字！')
        return
      }
      fldmds.push({
        fldmdName: fldItem.fieldData.fldmdName,
        fldmdNameI18n: fldItem.fieldData.fldmdNameI18n,
        fldmdkwd: fldItem.fieldData.fldmdkwd,
        i18nLabels: fldItem.fieldData.i18nLabels,
        offsetx: fldItem.fieldData.offsetx,
        offsety: fldItem.fieldData.offsety,
        offsetz: fldItem.fieldData.offsetz,
        orient: fldItem.fieldData.orient,
        passive: fldItem.fieldData.passive,
        sensorFusionUnit: !fldItem.fieldData.sensorFusionUnit ? "" : fldItem.fieldData.sensorFusionUnit,
        sensorFusionUnitSettings: fldItem.fieldData.sensorFusionUnitSettings,
        smds: []
      })
      if (addAgentKey && fldItem.fieldData.fldmdkey != '') {
        fldmds[fldmds.length - 1].fldmdkey = fldItem.fieldData.fldmdkey
      }
      if (fldItem.children.length > 0) {
        for (const f of fldItem.children) {
          if (!addAgentKey || f.data.fldid == '' || f.data.modsig == '') {
            delete f.data.modsig
            delete f.data.fldid
          }
          if(!f.data.sensorCorePlugin) {
            message.error('请选择感知范围插件！')
            return
          }
          fldmds[fldI].smds.push(f.data)
        }
      }
    }
    agentCopy.fldmds = fldmds
    agentCopy.oodas = reactive([])
    for (const iterator of agentConfigArray[0].children) {
      if (iterator.key == '10-1') {
        for (const item of iterator.children) {
          if (item.parameters.scriptId == '') {
            delete item.parameters.scriptId
          }
          if (item.parameters.oodaScriptList) {
            item.parameters.oodaScript = item.parameters.oodaScriptList.split("\n")
          }
          let aa = deepCopy(item.parameters.oodaScriptList)
          delete item.parameters.oodaScriptList
          agentCopy.oodas.push({ ...item.parameters })
          item.parameters.oodaScriptList = aa
        }
        break
      }
    }
    agentCopy.modelUrlSymbols = [{
      // "symbolSeries": agentCopy.symbolSeries,
      "symbolName": agentCopy.symbolName,
      "thumbnail": agentCopy.thumbnail
    }]
    agentCopy.modelAbstracted = [{
      "abstProfileFrame": 0,
      "abstProfileResolution": 13,
      "abstProfileLonLat": [],
      "abstProfileCarteXY": [],
      "abstHeightResolution": 12,
      "abstHeights": []
    }]
    // 动力学数据
    //处理动力学数据
    const processDynamics = (items, targetArray) => {
      targetArray.length = 0; // 清空目标数组
      let dynamicItem = deepCopy(items)
      for (const item of dynamicItem) {
        if (typeof item.dynamics.dynSettings === 'string') {
          item.dynamics.dynSettings = JSON.parse(item.dynamics.dynSettings);
        }
        if (typeof item.dynamics.dynSettings.pluginDefaultSettings !== 'string') {
          item.dynamics.dynSettings.pluginDefaultSettings = JSON.stringify(item.dynamics.dynSettings.pluginDefaultSettings);
        } else {
          item.dynamics.dynSettings.pluginDefaultSettings = item.dynamics.dynSettings.pluginDefaultSettings;
        }
        targetArray.push({ ...item.dynamics });
      }
    };
    //循环树节点中的动力学数据
    for (const iterator of agentConfigArray[0].children) {
      if (iterator.key == '3-1') {
        if (iterator.children.length > 0) {
          for (const item of iterator.children) {
            switch (item.key) {
              case 'taskDynamics':
                if (item.children.length > 0) {
                  agentCopy.missionableDynamics = [];
                  processDynamics(item.children, agentCopy.missionableDynamics);
                } else {
                  agentCopy.missionable = false
                }
                break;
              case 'positionDynamics':
                if (item.children.length > 0) {
                  agentCopy.locatableDynamics = [];
                  processDynamics(item.children, agentCopy.locatableDynamics);
                } else {
                  agentCopy.locatable = false
                }
                break;
              case 'guidanceDynamics':
                if (item.children.length > 0) {
                  agentCopy.navigatableDynamics = [];
                  processDynamics(item.children, agentCopy.navigatableDynamics);
                } else {
                  agentCopy.navigatable = false
                }
                break;
              case 'rojectileDynamics':
                if (item.children.length > 0) {
                  agentCopy.freelanceableDynamics = [];
                  processDynamics(item.children, agentCopy.freelanceableDynamics);
                } else {
                  agentCopy.freelanceable = false
                }
                break;
            }
          }
        } else {
          agentCopy.missionable = false
          agentCopy.locatable = false
          agentCopy.navigatable = false
          agentCopy.freelanceable = false
        }
        break;
      }
    }
    saveAddAgentData(agentCopy, value)
}

const saveAddAgentData = (agentCopy, value) => {
  if (agentCopy.stopCond.vicinityDist == null) {
    agentCopy.stopCond.vicinityDist = 0
  }
  // console.log(JSON.stringify(agentCopy))
  editAgentsData(agentCopy).then(res => {
    if (res.code == 200) {
      addAgentKey = res.data
      agentConfigArray[0] = {
        title: 'Untitled Agent',
        key: 'UntitledAgentKey',
        formDataNode: {},
        // selectable:false,
        children: [{
          title: '子级实体',
          key: '1-1',
          type: '1',
          slots: {
            icon: 'subagentsIcon',
          },
          children: [],
        }, {
          title: '形式化模型',
          type: '2',
          key: '2-1',
          slots: {
            icon: 'abstmodelIcon',
          },
          disabled: true,
          children: [],
        }, {
          title: '动力学',
          key: '3-1',
          type: '3',
          slots: {
            icon: 'dynamicsIcon',
          },
          children: [],
        }, {
          title: '感知范围',
          type: '4',
          key: '4-1',
          slots: {
            icon: 'radarIcon',
          },
          children: [],
        }, {
          title: '通信协议栈',
          type: '13',
          key: '13-1',
          slots: {
            icon: 'Commstack',
          },
          children: [],
        }, {
          title: '任务路径',
          type: '5',
          key: '5-1',
          slots: {
            icon: 'missionPathIcon',
          },
          children: [],
        }, {
          title: '兴趣点（POI）',
          type: '6',
          key: '6-1',
          slots: {
            icon: 'poiIcon',
          },
          children: [],
        },
        {
          title: t('message.SpaceTimeAnnotation'),
          type: '15',
          key: '15-1',
          slots: {
            icon: 'poiIcon',
          },
          children: [],
        },
        {
          title: '约束围栏',
          type: '7',
          key: '7-1',
          slots: {
            icon: 'fencesIcon',
          },
          disabled: true,
          children: [],
        }, {
          title: '参数定义',
          type: '8',
          key: '8-1',
          slots: {
            icon: 'vardefsIcon',
          },
          children: [],
        }, {
          title: '动作/指令',
          type: '9',
          slots: {
            icon: 'axnIcon',
          },
          key: '9-1',
          children: [],
        }, {
          title: '感知行为（OODA）',
          type: '10',
          key: '10-1',
          slots: {
            icon: 'oodaIcon',
          },
          children: [],
        }, {
          title: '行为树',
          type: '11',
          key: '11-1',
          slots: {
            icon: 'treeIcon',
          },
          children: [],
        }, {
          title: '条令',
          type: '12',
          key: '12-1',
          slots: {
            icon: 'doctrine',
          },
          children: [],
        }, {
          title: '认知模型',
          type: '14',
          key: '14-1',
          slots: {
            icon: 'CognitiveModel',
          },
          // disabled: true,
          children: [],
        },
        {
          title: t('message.evaluationIndicators'),
          type: '16',
          key: '16-1',
          slots: {
            icon: 'evaluationIndicatorsIcon',
          },
          disabled: false,
          children: [],
        }],
      }
      isOODAofAxns.value = 0
      // 假设selectSubAgentModel是你想要删除的实体
      getAgentDetails(addAgentKey)
      if (selectSubAgentModel) {
        scene.remove(selectSubAgentModel);
        draggeControl.detach(selectSubAgentModel);
        // 清除引用
        selectSubAgentModel = null;
      }
      //所有配置都使用的同一个保存按钮和接口，为了避免重复添加，所以需要在添加后拿到返回的agentkey，去请求详情接口
      // isOODAofAxns.value = 0
      // saveSmdAgent(res.data.data)
      if (route.query.agentKey) {
        if (value !== 1) {
          message.success('修改成功！')
        }
      } else {
        message.success('新增成功！')
      }
    } else {
      if (res.data) {
        if (res.data.errors) {
          const resultString = res.data.errors
            .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
            .join('\n'); // 每个对象的字符串用换行符分隔

          message.error(resultString)
        } else {
          message.error(res.message)
        }
      } else {
        essage.error(res.message)
      }
      message.error('保存失败！')
    }
  })
}
let requestType = ref('')
if(window.requestType === 'unified') {
  requestType.value = 'lavic-core'
}else {
  requestType.value = 'lavic_model'
}

const saveSmdAgent = (data) => {
  let smd = addAgent.smds[0]
  smd.agentKey = data
  smd.offsetz = 0
  const saveFldmdUrl = `${window.BaseUrl}/${requestType.value}/saveFldmdForAgent`
  axios.post(saveFldmdUrl, smd, {
    headers: {
      // 添加Authorization头部
      'Authorization': 'admin-Token=' + sessionStorage.getItem('token'),
      // 如果有其他headers，也可以在这里添加
    }
  }).then(reslove => {
    if (reslove.data.code == 200) {
      message.success('保存成功！');
    }
  })
}

//循环data，改变任务路径的颜色，选中的任务路径为红色线蓝点，其他未选中的任务路径为黄色线绿点
const forLoopAgenWayPointChangeColor = (data) => {
  for (const iterator of data) {
    if (iterator.parameters) {
      if (iterator.parameters.wpsKey != '') {
        if (selectedKeys.value[0] != iterator.parameters.wpsKey) {
          if (iterator.parameters.wayPointsEntityId) {
            let Lineentity = viewers.entities.getById(iterator.parameters.wayLineEntityID)
            Lineentity.polyline.material = Cesium.Color.YELLOW;
            for (const wayPItem of iterator.parameters.wayPointsEntityId) {
              let entity = viewers.entities.getById(wayPItem)
              entity.point.color = Cesium.Color.GREEN;
            }
          }
        }
      } else {
        let key = selectedKeys.value[0]
        let targetItem = itemMap.get(key)
        if (iterator.parameters.wayLineEntityID) {
          let Lineentity = viewers.entities.getById(iterator.parameters.wayLineEntityID)
          if (iterator.parameters.wayLineEntityID == targetItem.parameters.wayLineEntityID) {
            Lineentity.polyline.material.color = Cesium.Color.RED;
          } else {
            Lineentity.polyline.material.color = Cesium.Color.YELLOW;
          }
          for (const wayPItem of iterator.parameters.wayPointsEntityId) {
            let entity = viewers.entities.getById(wayPItem)
            if (iterator.parameters.wayLineEntityID == targetItem.parameters.wayLineEntityID) {
              entity.point.color = Cesium.Color.BLUE;
            } else {
              entity.point.color = Cesium.Color.GREEN;
            }
          }
        }
      }
    }
  }
}
let itemMap = new Map();

function buildItemMap (root) {
  let stack = [...root];
  while (stack.length) {
    let node = stack.pop();
    if (node) {
      itemMap.set(node.key, node);
      if (node.children) {
        stack.push(...node.children);
      }
    }
  }
}

//点击选择的poi后改变其他的颜色
const forLoopAgenPoiChangeColor = (data) => {
  for (const iterator of data) {
    if (iterator.parameters) {
      if (iterator.parameters.poiKey != '') {
        if (selectedKeys.value[0] != iterator.parameters.poiKey) {
          if (iterator.parameters.wayPointsEntityId) {
            let entity = viewers.entities.getById(iterator.parameters.wayPointsEntityId)
            if (iterator.parameters.poiDirection < 0) {
              entity.point.color = Cesium.Color.BLUE;
            } else {
              entity.model.color = Cesium.Color.BLUE;
            }
          }
        }
      } else {
        let key = selectedKeys.value[0]
        let targetItem = itemMap.get(key);
        if (iterator.parameters.wayPointsEntityId) {
          let entity = viewers.entities.getById(iterator.parameters.wayPointsEntityId)
          if (iterator.parameters.wayPointsEntityId == targetItem.parameters.wayPointsEntityId) {
            if (iterator.parameters.poiDirection < 0) {
              entity.point.color = Cesium.Color.RED;
            } else {
              entity.model.color = Cesium.Color.RED;
            }
          } else {
            if (iterator.parameters.poiDirection < 0) {
              entity.point.color = Cesium.Color.BLUE;
            } else {
              entity.model.color = Cesium.Color.BLUE;
            }
          }
        }
      }
    }
  }
}
let agentMap = new Map();
function buildAgent (root) {
  for (let i = 0; i < root.length; i++) {
    if (root[i]) {
      agentMap.set(root[i].key, root[i]);
      if (root[i].children) {
        buildAgent(root[i].children);
      }
    }
  }
}

function findItem (key, root) {
  agentMap.clear();
  buildAgent(root);
  return agentMap.get(key);
}
//把模型添加到第一个点
const canvasAddModel = () => {
  let modelEntity
  if (wayPonintsDataConfig.wps.length > 0) {
    if (wayPonintsDataConfig.modelEntity) {
      viewers.entities.removeById(wayPonintsDataConfig.modelEntity);
      wayPonintsDataConfig.modelEntity = null
    }
    modelEntity = viewers.entities.add({
      position: Cesium.Cartesian3.fromDegrees(wayPonintsDataConfig.wps[0].longitude, wayPonintsDataConfig.wps[0].latitude, wayPonintsDataConfig.wps[0].height),
      model: {
        uri: AgentModelUrl.value,
        scale: 1.0,
        minimumPixelSize: 128,
        maximumScale: 20000
      }
    });
    wayPonintsDataConfig.modelEntity = modelEntity.id
    // 获取线段的第一个点和第二个点
    let point1 = Cesium.Cartesian3.fromDegrees(wayPonintsDataConfig.wps[0].longitude, wayPonintsDataConfig.wps[0].latitude, wayPonintsDataConfig.wps[0].height);
    let point2 = Cesium.Cartesian3.fromDegrees(wayPonintsDataConfig.wps[1].longitude, wayPonintsDataConfig.wps[1].latitude, wayPonintsDataConfig.wps[1].height);

    // 计算从模型的当前位置到线段的下一个点的四元数
    let direction = Cesium.Cartesian3.subtract(point1, point2, new Cesium.Cartesian3()); // 取反方向
    direction = Cesium.Cartesian3.normalize(direction, new Cesium.Cartesian3());
    let right = Cesium.Cartesian3.cross(direction, Cesium.Cartesian3.UNIT_Z, new Cesium.Cartesian3());
    right = Cesium.Cartesian3.normalize(right, right);
    let up = Cesium.Cartesian3.cross(right, direction, new Cesium.Cartesian3());
    let rotationMatrix = new Cesium.Matrix3();
    Cesium.Matrix3.setColumn(rotationMatrix, 0, right, rotationMatrix);
    Cesium.Matrix3.setColumn(rotationMatrix, 1, direction, rotationMatrix);
    Cesium.Matrix3.setColumn(rotationMatrix, 2, up, rotationMatrix);
    let orientation = Cesium.Quaternion.fromRotationMatrix(rotationMatrix);

    // 添加俯仰角
    let pitch = Cesium.Math.toRadians(25);
    let hpr = new Cesium.HeadingPitchRoll(0, pitch, 0);
    let pitchQuaternion = Cesium.Quaternion.fromHeadingPitchRoll(hpr);
    orientation = Cesium.Quaternion.multiply(orientation, pitchQuaternion, new Cesium.Quaternion());
    // 设置模型的朝向
    modelEntity.orientation = orientation;
  }
}

//树控件的选择事件
const changeAgentTree = async (selectedKey, e) => {
  overSave.value = false  //保存可用
  let isOffset
  isOODAofAxns.value = 0
  // 后面的等待300ms再执行
  await new Promise((resolve) => {
    setTimeout(() => {
      resolve();
    }, 10);
  });
  if (selectedKey.length > 1) {
    for (const iterator of selectedKey) {
      if (iterator.includes('offset')) {
        // 如果选中的是以 "1-1-" 开头的节点，允许多选
        selectTreeNodeKey.value = selectedKey;
        selectedKey.value = selectedKey;
        draggeControl.detach();
        isOODAofAxns.value = 0;
        // let targetItem = itemMap.get(iterator);
        let targetItem = findItem(iterator, agentConfigArray[0].children);
        const entity = scene.getObjectByProperty('uuid', targetItem.parameters.entityUUID);
        entity.traverse(function (child) {
          if (child instanceof THREE.Mesh) {
            child.material.color.setHex(0x00ffff); // 设置为选中色
          }
        });
        isOffset = 1
      } else {
        // 否则，清除其他的选择，只保留当前选择的节点
        selectTreeNodeKey.value = selectedKey[selectedKey.length - 1];
        selectedKeys.value = [selectedKey[selectedKey.length - 1]];
        isOffset = 0
        break
      }
    }
  }

  if (isOffset == 1) {
    return
  }
  if (selectedKey.length == 0) {
    isOODAofAxns.value = 0
    isAddAgent.value = false
    return
  }
  if (selectedKey == agentConfigArray[0].key) {
    agentConfig = reactive(e.node.formDataNode)
    isOODAofAxns.value = 3
    return
  } else {
    isOODAofAxns.value = 0
  }

  if (e.node.parent) {
    //动作
    if (e.node.parent.key == '9-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 2
      agentAxnsConfig = e.node.parameters
      setTimeout(() => {
        isOODAofAxns.value = 1
      }, 10);
      return
    } else if (e.node.parent.key == '15-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 17
      tsmarksConfig.value = e.node.parameters
    } else if (e.node.parent.key == '16-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 19
      evalIndexesConfig.value = e.node.parameters
    } else if (e.node.parent.key == '13-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 15
      e.node.parameters.comStackLayers.map(item => {
        item.pluginSettingsData = JSON.stringify(item.pluginObjectSetting);
        return item;
      });
      commStackConfig.value = e.node.parameters
      return
    } else if (e.node.parent.key == '11-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 13
      treeConfig.value = e.node.parameters
      return
    } else if (e.node.parent.key == '10-1') {
      //ooda
      selectAxnsKey.value = selectedKeys.value[0]
      // isOODAofAxns.value = 2
      oodaConfig = e.node.parameters
      oodaConfig.oodaScriptList = e.node.parameters.oodaScriptList

      setTimeout(() => {
        isOODAofAxns.value = 2
      }, 10);
      return
    } else if (e.node.parent.key == '12-1') {
      //条令
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 14
      doctrineFormData.value = e.node.parameters
      return
    } else if (e.node.parent.key == '8-1') {
      //设置参数
      selectAxnsKey.value = selectedKey[0]
      isOODAofAxns.value = 7
      vardefsConfig.value = e.node.parameters
      return
    } else if (e.node.parent.key == '6-1') {
      //POIs
      selectAxnsKey.value = selectedKey[0]
      isOODAofAxns.value = 8
      pois.value = e.node.parameters
      if (pois.value.poiPoint.length > 0) {
        let point = pois.value.poiPoint; // 移动到数组的第一个点
        pois.value.isShowClearPOI = true
        // setTimeout(() => {
        let destination = Cesium.Cartesian3.fromDegrees(point[0], point[1], 1000);
        if (pois.value.wayPointsEntityId) {
          let entity = viewers.entities.getById(pois.value.wayPointsEntityId)
          if (pois.value.poiDirection < 0) {
            entity.point.color = Cesium.Color.RED;
          } else {
            entity.model.color = Cesium.Color.RED;
          }
        }
        forLoopAgenPoiChangeColor(agentConfigArray[0].children[6].children)
        if (viewers) {
          viewers.camera.flyTo({
            destination: destination,
            orientation: {
              roll: 0.0
            },
            duration: 2
          });
          // viewers.scene.render()
        }
        // }, 10);
      } else if (pois.value.poiGeoJSON) {
        //geojson暂时不标准所以需要找到其中的经纬度进行单独的添加,因为不标准的问题所以涉及到了wayPointsEntityId的设置问题
        // pois.value.poiGeoJSON.features[0].geometry.coordinates[0]
      }
      return
    } else if (e.node.parent.key == '5-1') {
      //任务路径
      selectAxnsKey.value = selectedKeys.value[0]
      if (wayPonintsDataConfig.modelEntity) {
        viewers.entities.removeById(wayPonintsDataConfig.modelEntity);
        wayPonintsDataConfig.modelEntity = null
      }
      isOODAofAxns.value = 6
      wayPonintsDataConfig = e.node.parameters

      setTimeout(() => {
        if (e.node.parameters.wps.length > 0) {
          let destination = Cesium.Cartesian3.fromDegrees(e.node.parameters.wps[1].longitude, e.node.parameters.wps[1].latitude, e.node.parameters.wps[1].height + 7000);
          viewers.camera.flyTo({
            destination: destination,
            orientation: {
              roll: 0.0
            },
            duration: 2
          });
        }
        if (wayPonintsDataConfig.wayLineEntityID) {
          for (const wayPItem of wayPonintsDataConfig.wayPointsEntityId) {
            let entity = viewers.entities.getById(wayPItem)
            entity.point.color = Cesium.Color.BLUE;
          }
          // 设置
          let Lineentity = viewers.entities.getById(wayPonintsDataConfig.wayLineEntityID)
          Lineentity.polyline.material = Cesium.Color.RED;
          forLoopAgenWayPointChangeColor(agentConfigArray[0].children[5].children)
          canvasAddModel()
        }
      }, 100);
      return
    } else if (e.node.parent.key == '1-1') {
      //子实体
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 10
      subagents = reactive(e.node.parameters)
      return
    } else if (e.node.parent.key.includes('Dynamics')) {
      //如果key中包含Dynamics则为动力学
      selectedKey.value = selectedKey;
      selectTreeNodeKey.value = selectedKey;
      isOODAofAxns.value = 18;
    }
  }
  if (selectedKey[0] == '3-1') {
    isOODAofAxns.value = 9
    return
  }
  if (selectedKey[0] == '14-1') {
    isOODAofAxns.value = 16
    return
  }
  if (selectedKey[0] == '4-1') {
    isAddAgent.value = true
    return
  }
  if (e.node.parent.key == '4-1') {
    let mesh
    if (draggeControl) {
      draggeControl.detach()
      scene.traverse((object) => {
        if (object.uuid === e.selectedNodes[0].fieldModel) {
          mesh = object;
        }
      });
      await draggeControl.attach(mesh);
      draggeControl.addEventListener('change', function () {
        onTransformChange(mesh, 2);
      });
    }
    fldmdsConfig.value = reactive(e.selectedNodes[0].fieldData)
    fldmdsConfig.value.fieldModel = mesh.uuid
    isAddAgent.value = true
    isOODAofAxns.value = 4
    return
  }

  if (e.node.parent.parent) {
    if (e.node.parent.parent.key == '4-1') {
      // domainConfig = reactive({})
      // isOODAofAxns.value = 0
      domainConfig.value = e.selectedNodes[0].data
      isAddAgent.value = true
      isOODAofAxns.value = 5
      return
    } else if (e.node.parent.parent.key == '1-1') {
      //选中的节点为偏移量时
      // let checkEntity = scene.getObjectByProperty('uuid', childVolumeOffsetsConfig.entityUUID)
      // findTreeCopyData(agentConfigArray[0].children,childVolumeOffsetsConfig)
      childVolumeOffsetsConfig = reactive(e.selectedNodes[0].parameters)
      if (selectSubAgentModel) {
        selectSubAgentModel.traverse(function (child) {
          if (child instanceof THREE.Mesh) {
            child.material.color.setHex(0xffffff); // 设置为白色
          }
        });
      }
      selectSubAgentModel = scene.getObjectByProperty('uuid', childVolumeOffsetsConfig.entityUUID);
      if (selectSubAgentModel) {
        selectSubAgentModel.traverse(function (child) {
          if (child instanceof THREE.Mesh) {
            child.material.color.setHex(0x00ffff); // 设置为选中色
          }
        });
        // scene.add(gltf.scene);
        // draggeControl = new TransformControls(camera, renderer.domElement);
        //设置坐标轴
        draggeControl.attach(selectSubAgentModel);
        draggeControl.addEventListener('change', function () {
          onTransformChange(selectSubAgentModel, 1);
        });
        isOODAofAxns.value = 11
      }

      return
    }
  }

}

const isSelected = (index) => {
  return selectedModelIndex.value === index;
};

const selectModel = (index) => {
  selectedModelIndex.value = isSelected(index) ? null : index;
};

const toggleModelAxis = (index) => {
  const prevModelIndex = selectedModelIndex.value;
  selectModel(index);
  if (prevModelIndex !== null && model && model.children && model.children.length > 0) {
    const prevModelAxes = model.children.filter(child => child instanceof THREE.ArrowHelper);
    prevModelAxes.forEach(axis => {
      axis.visible = false;
    });
    renderer.render(scene, camera);
  }
  if (index !== null && model && model.children && model.children.length > 0) {
    const modelAxes = model.children.filter(child => child instanceof THREE.ArrowHelper);
    modelAxes.forEach(axis => {
      axis.visible = isSelected(index);
    });
    renderer.render(scene, camera);
  }
};
// 计算相机距离
const calculateCameraDistance = (modelSize) => {
  const maxSize = Math.max(modelSize.x, modelSize.y, modelSize.z);
  const distance = maxSize * 2; // 适当的缩放因子，可根据实际需求调整
  return distance;
}

// 计算相机视野
const calculateCameraFOV = (modelSize) => {
  const maxSize = Math.max(modelSize.x, modelSize.y, modelSize.z);
  const fov = Math.atan(maxSize / (2 * calculateCameraDistance(modelSize))) * (180 / Math.PI) * 2;
  return fov;
}

// 创建射线的函数
const createRay = (from, to) => {
  const normalizedDirection = to.clone().sub(from).normalize();
  const geom = new THREE.BufferGeometry().setFromPoints([from, to]);
  const mat = new THREE.LineBasicMaterial({ color: 0xffffff }); //射线材质
  mat.linewidth = 3;
  mat.vertexColors = true;
  const color1 = new THREE.Color(0xff0000);
  const color2 = new THREE.Color(0x0000ff);
  geom.setAttribute('color', new THREE.Float32BufferAttribute([color1.g, color1.r, color1.b, color2.b, color2.r, color2.g], 3));
  const ray = new THREE.Line(geom, mat);
  ray.ray = new THREE.Ray(from.clone(), normalizedDirection); // 使用归一化的方向向量
  ray.arrow = true;
  return ray;
};

// 计算垂直圆形边界上的顶点
const getVerticalCircleEdgePoints = (center, radius, segments) => {
  const points = [];
  for (let i = 0; i < segments; i++) {
    const theta = (i / segments) * Math.PI * 2;
    const x = center.x + radius * Math.cos(theta);
    const z = center.z + radius * Math.sin(theta);
    points.push(new THREE.Vector3(x, center.y, z));
  }
  return points;
}
// 计算平行圆形边界上的顶点
const getHorizontalCircleEdgePoints = (center, radius, segments) => {
  const points = [];
  for (let i = 0; i < segments; i++) {
    const theta = (i / segments) * Math.PI * 2;
    const x = center.x + radius * Math.cos(theta);
    const y = center.y + radius * Math.sin(theta);
    points.push(new THREE.Vector3(x, y, center.z));
  }
  return points;
}
//根据传过来的选中的点对象去找对应的另一个点的对象
const getOtherPoint = (currentPoint) => {
  if (currentPoint.name.includes('pointVertical')) {
    if (currentPoint.name == 'pointVertical1') {
      for (let index = 0; index < currentPoint.parent.children.length; index++) {
        const element = currentPoint.parent.children[index];
        if (element.name == 'pointVertical2') {
          return element
        }
      }
    } else {
      for (let index = 0; index < currentPoint.parent.children.length; index++) {
        const element = currentPoint.parent.children[index];
        if (element.name == 'pointVertical1') {
          return element
        }
      }
    }
  } else {
    if (currentPoint.name == 'pointHorizontal1') {
      for (let index = 0; index < currentPoint.parent.children.length; index++) {
        const element = currentPoint.parent.children[index];
        if (element.name == 'pointHorizontal2') {
          return element
        }
      }
    } else {
      for (let index = 0; index < currentPoint.parent.children.length; index++) {
        const element = currentPoint.parent.children[index];
        if (element.name == 'pointHorizontal1') {
          return element
        }
      }
    }
  }
}
const createSectorGeometry = (startPoint, endPoint, centerPoint, radius, segments) => {
  // 使用THREE.CircleGeometry生成扇形几何体
  const geom = new THREE.CylinderGeometry(5, 20, 4);
  return geom;
}

//计算射线角度
const positionXYToAngleRad = (position) => {
  if (position.y > 0) {
    return Math.acos(position.x)
  } else {
    return 2 * Math.PI - Math.acos(position.x)
  }
}

const positionXYToAngleDeg = (position) => {
  return positionXYToAngleRad(position) / Math.PI * 180
}

const positionXZToAngleRad = (position) => {
  if (position.z > 0) {
    return Math.acos(position.x)
  } else {
    return 2 * Math.PI - Math.acos(position.x)
  }
}

const positionXZToAngleDeg = (position) => {
  return positionXZToAngleRad(position) / Math.PI * 180
}
let positionCopy
// 感知范围轴移动
const initControls = () => {
  if (!scene) {
    return
  }
  const fieldsGroup = scene.children.filter(child => child.name.startsWith('fields'));
  for (const fgroup of fieldsGroup) {
    const circleGroups = fgroup.children.filter(child => child.name.startsWith('camGroup'));
    for (const circleGroup of circleGroups) {
      const pointArray = [];
      // const isVerticalCircle = circleGroup.name.includes('pointVertical');
      for (const element of circleGroup.children) {
        if (element.name == 'horizontalCircleGroup') { // 仅选择圆点进行拖拽控制
          for (const e of element.children) {
            if (e.name.includes('point')) { // 仅选择圆点进行拖拽控制
              const circleCenter = new THREE.Vector3(0, 0, 0); // 圆心的坐标，根据你的场景设置
              const circlePoints = getHorizontalCircleEdgePoints(circleCenter, 1, 500)
              pointArray.push({ object: e, circlePoints });
            }
          }
        } else {
          if (element.name == 'verticalCircleGroup') {
            for (const e of element.children) {
              if (e.name.includes('point')) { // 仅选择圆点进行拖拽控制
                const circleCenter = new THREE.Vector3(0, 0, 0); // 圆心的坐标，根据你的场景设置
                // const isVertical = element.name.includes('Vertical');
                const circlePoints = getVerticalCircleEdgePoints(circleCenter, 1, 500)
                pointArray.push({ object: e, circlePoints });
              }
            }
          }
        }
      }
      let dragControls = new DragControls(pointArray.map(item => item.object), camera, renderer.domElement);
      //拖拽开始
      dragControls.addEventListener('dragstart', function (event) {
        controls.enabled = false; //禁止相机等移动
      });
      //拖拽中
      dragControls.addEventListener('drag', function (event) {
        const newPosition = event.object.position.clone();
        positionCopy = newPosition
        const circlePoints = pointArray.find(item => item.object === event.object).circlePoints;
        const isVerticalCircle = event.object.name.includes('pointVertical'); // 判断是否是垂直圆
        // 如果是垂直圆并且x小于0，将x坐标限制为0
        if (isVerticalCircle) {
          // 限制 x 最小为 0
          newPosition.x = Math.max(0, newPosition.x);
          // 如果限制了 x,也要限制 z
          if (newPosition.x == 0) {
            newPosition.z = event.object.position.z;
          }
        } else {
          //判断方位角的圆形最大拖动角度为180
          if (event.object.name == 'pointHorizontal1') {
            for (let index = 0; index < event.object.parent.children.length; index++) {
              const element = event.object.parent.children[index];
              if (element.name == 'pointHorizontal2') {
                let theta_half = positionXYToAngleDeg(event.object.position)
                let theta_center = positionXYToAngleDeg(getOtherPoint(event.object).position)
                let drangeAngel = theta_center < theta_half ? theta_half - theta_center : 360 - theta_center + theta_half
                if (drangeAngel > 180 || isNaN(drangeAngel)) {
                  newPosition.x = Math.max(newPosition.x, -getOtherPoint(event.object).position.x);
                  // 限制 y 最大值为 otherPoint 的相反数
                  newPosition.y = Math.max(newPosition.y, -getOtherPoint(event.object).position.y);
                }
                break
              }
            }
          } else {
            //判断拖动的是否是角平分线的点
            for (let index = 0; index < event.object.parent.children.length; index++) {
              const element = event.object.parent.children[index];
              if (element.name == 'pointHorizontal1') {
                let theta_half = positionXYToAngleDeg(getOtherPoint(event.object).position)
                let theta_center = positionXYToAngleDeg(event.object.position)
                let drangeAngel = theta_center < theta_half ? theta_half - theta_center : 360 - theta_center + theta_half
                if (drangeAngel > 180 || isNaN(drangeAngel)) {
                  newPosition.x = Math.max(newPosition.x, -getOtherPoint(event.object).position.x);
                  // 限制 y 最大值为 otherPoint 的相反数
                  newPosition.y = Math.max(newPosition.y, -getOtherPoint(event.object).position.y);
                }
                break
              }
            }
          }
        }
        const mousePoint = isVerticalCircle
          ? new THREE.Vector3(newPosition.x, 0, newPosition.z)
          : new THREE.Vector3(newPosition.x, newPosition.y, 0);
        let minDist = Infinity;
        let closestPoint;
        for (let p of circlePoints) {
          const dist = p.distanceTo(mousePoint);
          if (dist < minDist) {
            minDist = dist;
            closestPoint = p;
          }
        }
        newPosition.copy(closestPoint);
        event.object.position.copy(newPosition);
        // 更新连接线的位置
        if (event.object.userData.line) {
          const line = event.object.userData.line;
          if (event.object.name == 'pointHorizontal2' || event.object.name == 'pointVertical2') {
            line.geometry.attributes.position.array[0] = newPosition.x * 5;
            line.geometry.attributes.position.array[1] = newPosition.y * 5;
            line.geometry.attributes.position.array[2] = newPosition.z * 5;
          } else {
            line.geometry.attributes.position.array[0] = newPosition.x;
            line.geometry.attributes.position.array[1] = newPosition.y;
            line.geometry.attributes.position.array[2] = newPosition.z;
          }

          line.geometry.attributes.position.needsUpdate = true;
          const circleCenter = new THREE.Vector3(0, 0, 0); // 根据你的场景设置
          // 计算从控制点到圆心的方向向量
          const direction = circleCenter.clone().sub(newPosition);
          // 更新射线的方向
          line.ray.direction.copy(direction.normalize());
          // line.geometry.attributes.position = newPosition.clone();
          line.geometry.verticesNeedUpdate = true;
        }
        // dragLine.geometry.attributes.position.needsUpdate = true;
      });

      dragControls.addEventListener('dragend', function (event) {
        controls.enabled = true;//解开禁止相机等移动
        // 查找与当前拖拽点相关联的另一个射线
        const currentPointId = event.object.name.includes('pointHorizontal')
        let treeNodeData
        for (const iterator of agentConfigArray[0].children[3].children) {
          if (iterator.fieldModel == event.object.parent.parent.parent.uuid) {
            fldmdsConfig.value = iterator.fieldData
            treeNodeData = iterator
          }
        }
        if (currentPointId) {
          if (event.object.name == 'pointHorizontal1') {
            for (let index = 0; index < event.object.parent.children.length; index++) {
              const element = event.object.parent.children[index];
              if (element.name == 'pointHorizontal2') {
                let theta_half = positionXYToAngleDeg(event.object.position)
                let theta_center = positionXYToAngleDeg(getOtherPoint(event.object).position)
                let drangeAngel = theta_center < theta_half ? theta_half - theta_center : 360 - theta_center + theta_half
                fldmdsConfig.value.smds[0].azimuthvangle = (drangeAngel * 2).toFixed(2)
                // if(treeNodeData.fieldData){
                treeNodeData.children[0].data.dazm = (drangeAngel * 2).toFixed(2)
                // }else{
                //   domainConfig.value.dazm = (drangeAngel * 2).toFixed(2)
                // }
                const objectsToRemove = [];
                event.object.parent.traverse((object) => {
                  if (object.name === 'sectorHorGroup') {
                    objectsToRemove.push(object); // 将要删除的对象添加到数组中
                  }
                });
                // 循环外部删除对象
                objectsToRemove.forEach((object) => {
                  event.object.parent.remove(object); // 从场景中移除对象
                });
                const geometry = new THREE.CircleGeometry(10, 500, positionXYToAngleRad(getOtherPoint(event.object).position), drangeAngel / 180 * Math.PI);
                // 创建材质
                const material = new THREE.MeshBasicMaterial({
                  color: 0x0D4787,
                  opacity: 0.3,
                  transparent: true
                });
                // 创建一个网格对象，将几何体和材质与之关联
                const coneMesh = new THREE.Mesh(geometry, material);
                coneMesh.material.side = THREE.DoubleSide;
                coneMesh.name = 'sector1Hor'
                const coneMesh1 = coneMesh.clone()
                coneMesh1.name = 'sector2Hor'
                coneMesh1.rotation.z = -drangeAngel / 180 * Math.PI
                const sectorGroup = new THREE.Group();
                sectorGroup.add(coneMesh, coneMesh1)
                sectorGroup.name = 'sectorHorGroup'
                event.object.parent.add(sectorGroup)
                break
              }
            }
          } else {
            for (let index = 0; index < event.object.parent.children.length; index++) {
              const element = event.object.parent.children[index];
              if (element.name == 'pointHorizontal1') {
                let theta_half = positionXYToAngleDeg(getOtherPoint(event.object).position)
                let theta_center = positionXYToAngleDeg(event.object.position)
                let drangeAngel = theta_center < theta_half ? theta_half - theta_center : 360 - theta_center + theta_half
                fldmdsConfig.value.smds[0].azimuthvangle = (drangeAngel * 2).toFixed(2)
                // if(editTreeNode.fieldData){
                treeNodeData.children[0].data.dazm = (drangeAngel * 2).toFixed(2)
                // }else{
                //   domainConfig.value.dazm = (drangeAngel * 2).toFixed(2)
                // }
                const objectsToRemove = [];
                event.object.parent.traverse((object) => {
                  if (object.name === 'sectorHorGroup') {
                    objectsToRemove.push(object); // 将要删除的对象添加到数组中
                  }
                });
                // 循环外部删除对象
                objectsToRemove.forEach((object) => {
                  event.object.parent.remove(object); // 从场景中移除对象
                });
                const geometry = new THREE.CircleGeometry(10, 500, positionXYToAngleRad(event.object.position), drangeAngel / 180 * Math.PI);
                // 创建材质
                const material = new THREE.MeshBasicMaterial({
                  color: 0x0D4787,
                  opacity: 0.3,
                  transparent: true
                });
                // 创建一个网格对象，将几何体和材质与之关联
                const coneMesh = new THREE.Mesh(geometry, material);
                coneMesh.material.side = THREE.DoubleSide;
                coneMesh.name = 'sector1Hor'
                const coneMesh1 = coneMesh.clone()
                coneMesh1.name = 'sector2Hor'
                coneMesh1.rotation.z = -drangeAngel / 180 * Math.PI
                const sectorGroup = new THREE.Group();
                sectorGroup.add(coneMesh, coneMesh1)
                sectorGroup.name = 'sectorHorGroup'
                event.object.parent.add(sectorGroup)
                break
              }
            }
            const rotateAngle = Math.atan2(event.object.position.y, event.object.position.x);
            event.object.parent.parent.traverse((object) => {
              if (object.name === "verticalCircleGroup") {
                // 计算方向向量
                object.rotation.z = rotateAngle
              }
            });
          }
        } else {
          if (event.object.name == 'pointVertical1') {
            for (let index = 0; index < event.object.parent.children.length; index++) {
              const element = event.object.parent.children[index];
              if (element.name == 'pointVertical2') {
                let theta_half = positionXZToAngleDeg(event.object.position)
                let theta_center = positionXZToAngleDeg(getOtherPoint(event.object).position)
                let drangeAngel = theta_center < theta_half ? theta_half - theta_center : 360 - theta_center + theta_half
                fldmdsConfig.value.smds[0].pitchvangle = (drangeAngel * 2).toFixed(2)
                // if(editTreeNode.fieldData){
                treeNodeData.children[0].data.dpch = (drangeAngel * 2).toFixed(2)
                // }else{
                //   domainConfig.value.dpch = (drangeAngel * 2).toFixed(2)
                // }
                const objectsToRemove = [];
                event.object.parent.traverse((object) => {
                  if (object.name === 'verGroupSector') {
                    objectsToRemove.push(object); // 将要删除的对象添加到数组中
                  }
                });
                // 循环外部删除对象
                objectsToRemove.forEach((object) => {
                  event.object.parent.remove(object); // 从场景中移除对象
                });
                const geometry = new THREE.CircleGeometry(10, 500, positionXZToAngleRad(getOtherPoint(event.object).position), drangeAngel / 180 * Math.PI);
                // 创建材质
                const material = new THREE.MeshBasicMaterial({
                  color: 0x225723,
                  opacity: 0.3,
                  transparent: true
                });
                // const geometry2 = new THREE.CircleGeometry(10, 500, positionXZToAngleRad(getOtherPoint(event.object).position), drangeAngel / 180 * Math.PI);
                // 创建一个网格对象，将几何体和材质与之关联
                const coneMesh = new THREE.Mesh(geometry, material);
                coneMesh.material.side = THREE.DoubleSide;
                coneMesh.name = 'sector1Ver'
                const coneMesh1 = coneMesh.clone()
                coneMesh1.name = 'sector2Ver'
                coneMesh1.rotation.z = -drangeAngel / 180 * Math.PI
                const sectorGroup = new THREE.Group();
                sectorGroup.add(coneMesh, coneMesh1)
                sectorGroup.rotation.x = Math.PI / 2
                sectorGroup.name = 'verGroupSector'
                event.object.parent.add(sectorGroup)
                break
              }
            }
          } else {
            for (let index = 0; index < event.object.parent.children.length; index++) {
              const element = event.object.parent.children[index];
              if (element.name == 'pointVertical1') {
                let theta_half = positionXZToAngleDeg(getOtherPoint(event.object).position);
                let theta_center = positionXZToAngleDeg(event.object.position);
                let drangeAngel = theta_center < theta_half ? theta_half - theta_center : 360 - theta_center + theta_half;
                fldmdsConfig.value.smds[0].pitchvangle = (drangeAngel * 2).toFixed(2)
                // if(editTreeNode.fieldData){
                treeNodeData.children[0].data.dpch = (drangeAngel * 2).toFixed(2)
                // }else{
                //   domainConfig.value.dpch = (drangeAngel * 2).toFixed(2)
                // }
                const objectsToRemove = [];
                event.object.parent.traverse((object) => {
                  if (object.name === 'verGroupSector') {
                    objectsToRemove.push(object); // 将要删除的对象添加到数组中
                  }
                });
                // 循环外部删除对象
                objectsToRemove.forEach((object) => {
                  event.object.parent.remove(object); // 从场景中移除对象
                });
                const geometry = new THREE.CircleGeometry(10, 500, positionXZToAngleRad(event.object.position), drangeAngel / 180 * Math.PI);
                // 创建材质
                const material = new THREE.MeshBasicMaterial({
                  color: 0x225723,
                  opacity: 0.3,
                  transparent: true
                });
                // 创建一个网格对象，将几何体和材质与之关联
                const coneMesh = new THREE.Mesh(geometry, material);
                coneMesh.material.side = THREE.DoubleSide;
                coneMesh.name = 'sector1Ver';
                const coneMesh1 = coneMesh.clone();
                coneMesh1.name = 'sector2Ver';
                coneMesh1.rotation.z = -drangeAngel / 180 * Math.PI;
                const sectorGroup = new THREE.Group();
                sectorGroup.add(coneMesh, coneMesh1);
                sectorGroup.rotation.x = Math.PI / 2;
                sectorGroup.name = 'verGroupSector';
                event.object.parent.add(sectorGroup);
                break
              }
            }
          }
        }
        let horGeo
        const boundingBox = new THREE.Box3();
        event.object.parent.parent.traverse((object) => {
          if (object.name === "horizontalCircleGroup") {
            object.traverse((obj) => {
              obj.traverse((o) => {
                if (o.name == "sectorHorGroup") {
                  horGeo = o.children[0].geometry.clone();
                }
              });
              if (obj instanceof THREE.Mesh) {
                // 更新边界框以包含当前 mesh
                boundingBox.expandByObject(obj);
              }
            });
          }
        });
        const horizontalCircleGroupLength = boundingBox.max.x - boundingBox.min.x;
        let verticalGeo
        event.object.parent.parent.traverse((object) => {
          if (object.name === "verticalCircleGroup") {
            object.traverse((obj) => {
              obj.traverse((o) => {
                if (o.name == "verGroupSector") {
                  verticalGeo = o.children[0].geometry.clone();
                }
              });
            });
          }
        });
      });
    }
  }
}

let camNumber = 0
//创建传感器(感知范围)
const createCircleCombination = (center, radius, newPitch, newDazm, seleKey) => {
  const pointsHorizontal = [];
  const pointsVertical = [];
  const segments = 500;
  for (let i = 0; i < segments; i++) {
    const theta = (i / segments) * Math.PI * 2;
    const x = Math.cos(theta) * radius;
    const y = Math.sin(theta) * radius;
    pointsVertical.push(center.x + y, center.y, center.z + x);
  }
  for (let i = 0; i < segments; i++) {
    // 计算角度
    const theta = (i / segments) * Math.PI * 2;
    // 计算当前点在圆上的位置
    const x = Math.cos(theta) * radius;
    const z = Math.sin(theta) * radius;
    // 添加顶点
    pointsHorizontal.push(center.x + x, center.y + z, center.z);
  }
  pointsHorizontal.push(pointsHorizontal[0], pointsHorizontal[1], pointsHorizontal[2]);
  pointsVertical.push(pointsVertical[0], pointsVertical[1], pointsVertical[2]);

  const geometryHorizontal = new THREE.BufferGeometry();
  geometryHorizontal.setAttribute('position', new THREE.Float32BufferAttribute(pointsHorizontal, 3));
  const geometryVertical = new THREE.BufferGeometry();
  geometryVertical.setAttribute('position', new THREE.Float32BufferAttribute(pointsVertical, 3));

  const mat1 = new THREE.LineBasicMaterial({
    color: 0x000000,
    linewidth: 5
  });

  const mat2 = new THREE.LineBasicMaterial({
    color: 0x000000,
    linewidth: 5
  });
  const circleHorizontal = new THREE.Line(geometryHorizontal, mat1);
  const circleVertical = new THREE.Line(geometryVertical, mat2);
  //组合group
  const circleCombination = new THREE.Group();
  // 创建圆形上的四个点和四条射线
  const end1Horizontal = new THREE.Vector3(center.x, center.y + 1, center.z);
  const end2Horizontal = new THREE.Vector3(center.x + 1, center.y, center.z);
  const end1Vertical = new THREE.Vector3(center.x, center.y, center.z + 1);
  const end2Vertical = new THREE.Vector3(center.x + 1, center.y, center.z);

  //创建圆形上面的点
  const pointGeo = new THREE.SphereGeometry(0.05);
  const pointMat = new THREE.MeshBasicMaterial({ color: 0x0D4787 });
  const pointMat1 = new THREE.MeshBasicMaterial({ color: 0x225723 });
  const point1Horizontal = new THREE.Mesh(pointGeo, pointMat);
  const point2Horizontal = new THREE.Mesh(pointGeo, pointMat);
  const point1Vertical = new THREE.Mesh(pointGeo, pointMat1);
  const point2Vertical = new THREE.Mesh(pointGeo, pointMat1);
  point1Horizontal.position.copy(end1Horizontal);
  point2Horizontal.position.copy(end2Horizontal);
  point1Vertical.position.copy(end1Vertical);
  point2Vertical.position.copy(end2Vertical);
  //创建射线
  const ray1Horizontal = createRay(point1Horizontal.position, center);
  const ray2Horizontal = createRay(new THREE.Vector3(center.x, center.y - 5, center.z), center);
  const ray1Vertical = createRay(point1Vertical.position, center);
  const ray2Vertical = createRay(new THREE.Vector3(center.x + 5, center.y, center.z), center);

  point1Horizontal.userData.line = ray1Horizontal
  point2Horizontal.userData.line = ray2Horizontal
  point1Vertical.userData.line = ray1Vertical
  point2Vertical.userData.line = ray2Vertical

  //生成平行圆/方位角的扇形
  let theta_half = positionXYToAngleDeg(point1Horizontal.position)
  let theta_center = positionXYToAngleDeg(point2Horizontal.position)
  let drangeAngel = theta_center < theta_half ? theta_half - theta_center : 360 - theta_center + theta_half
  const geometry = new THREE.CircleGeometry(10, 500, positionXYToAngleRad(point2Horizontal.position), drangeAngel / 180 * Math.PI);
  // 创建材质
  const material = new THREE.MeshBasicMaterial({
    color: 0x0D4787,
    opacity: 0.3,
    transparent: true
  });
  // 创建一个网格对象，将几何体和材质与之关联
  const coneMesh = new THREE.Mesh(geometry, material);
  coneMesh.material.side = THREE.DoubleSide;
  coneMesh.renderOrder = 1; // 设置渲染顺序
  coneMesh.name = 'sector1Hor'
  const coneMesh1 = coneMesh.clone()
  coneMesh1.name = 'sector2Hor'
  coneMesh1.rotation.z = -drangeAngel / 180 * Math.PI
  coneMesh1.renderOrder = 1; // 设置渲染顺序
  const sectorHorGroup = new THREE.Group()
  sectorHorGroup.add(coneMesh, coneMesh1)
  sectorHorGroup.name = 'sectorHorGroup'
  //生成垂直圆、俯仰角的扇形
  let theta_halfV = positionXZToAngleDeg(point1Vertical.position)
  let theta_centerV = positionXZToAngleDeg(point2Vertical.position)
  let drangeAngelV = theta_centerV < theta_halfV ? theta_halfV - theta_centerV : 360 - theta_centerV + theta_halfV
  const geometryV = new THREE.CircleGeometry(10, 500, positionXZToAngleRad(point2Vertical.position), drangeAngelV / 180 * Math.PI);
  // 创建材质
  const materialV = new THREE.MeshBasicMaterial({
    color: 0x225723,
    opacity: 0.3,
    transparent: true
  });
  // 创建一个网格对象，将几何体和材质与之关联 
  const coneMeshV = new THREE.Mesh(geometryV, materialV);
  coneMeshV.material.side = THREE.DoubleSide;
  coneMeshV.renderOrder = 1; // 设置渲染顺序
  coneMeshV.name = 'sector1Ver'
  const coneMesh1V = coneMeshV.clone()
  coneMesh1V.name = 'sector2Ver'
  coneMesh1V.rotation.z = -drangeAngelV / 180 * Math.PI
  coneMesh1V.renderOrder = 1; // 设置渲染顺序
  const sectorGroup = new THREE.Group();
  sectorGroup.add(coneMeshV, coneMesh1V)
  sectorGroup.rotation.x = Math.PI / 2
  sectorGroup.name = 'verGroupSector'
  //给可拖拽的点设置圆点
  point1Horizontal.name = 'pointHorizontal1'
  point2Horizontal.name = 'pointHorizontal2'
  point1Vertical.name = 'pointVertical1'
  point2Vertical.name = 'pointVertical2'
  const verCircleGroup = new THREE.Group()
  verCircleGroup.add(circleVertical, point1Vertical, point2Vertical, ray1Vertical, ray2Vertical, sectorGroup)
  verCircleGroup.name = 'verticalCircleGroup'
  const horCircleGroup = new THREE.Group()
  horCircleGroup.add(circleHorizontal, point1Horizontal, point2Horizontal, ray1Horizontal, ray2Horizontal, sectorHorGroup)
  horCircleGroup.name = 'horizontalCircleGroup'
  circleCombination.add(verCircleGroup, horCircleGroup);
  circleCombination.name = 'camGroup' + camNumber++
  setTimeout(() => {
    initControls()
  }, 3000);
  setTimeout(() => {
    if (newPitch) {
      changeCirclePitch(newPitch, seleKey)
    }
    if (newDazm) {
      changeCircleDazm(newDazm, seleKey)
    }
  }, 1000);
  return circleCombination
};

const dracoLoader = new DRACOLoader();
dracoLoader.setDecoderPath('/draco/'); // 设置 Draco 解码器文件的路径
//初始化canvas
const initCanvasModal = async (paramsThree) => {
  try {
    loadingThree.value = true
    // 创建场景
    scene = new THREE.Scene();
    scene.background = new THREE.Color(0xffffff);
    if (canvas.value) {
      // 创建相机
      const parent = canvas.value.parentElement;
      const width = parent.clientWidth;
      const height = parent.clientHeight;
      camera = new THREE.PerspectiveCamera(60, width / height, 0.1, 1000);
      // 创建渲染器  antialias抗锯齿
      renderer = new THREE.WebGLRenderer({ canvas: canvas.value, antialias: true });
      renderer.setSize(width, height);

      // 检查 WebGL 上下文是否创建成功
      if (!renderer.getContext()) {
        throw new Error('Error creating WebGL context');
      }

      let filePath = AgentModelUrl.value;
      let fileExtension = filePath.split('.').pop().split('?')[0];
      let loadType;
      switch (fileExtension) {
        case 'obj':
          // 使用OBJLoader加载文件
          loader = new OBJLoader();
          loadType = 1;
          break;
        case 'glb':
        case 'gltf':
          loader = new GLTFLoader();
          loadType = 2;
          break;
        case 'fbx':
        case 'FBX':
          // 使用FBXLoader加载文件
          loader = new FBXLoader();
          loadType = 3;
          break;
        default:
          console.error('Unsupported file format');
          return;
      }
      THREE.TextureLoader.prototype.flipY = false;
      THREE.TextureLoader.prototype.premultiplyAlpha = false;
      draggeControl = new TransformControls(camera, renderer.domElement);
      draggeControl.space = 'world';
      scene.add(draggeControl);
      draggeControl.setSize(0.5);
      let isDraggingTrasfrom = false;
      // 监听TransformControls的拖拽开始事件
      draggeControl.addEventListener('dragging-changed', (event) => {
        isDraggingTrasfrom = event.value;
        // 如果正在拖动，禁用相机控制；否则启用相机控制
        controls.enabled = !isDraggingTrasfrom;
      });
      // 判断模型文件是否需要 Draco 解压
      loader.setDRACOLoader(dracoLoader);

      loader.load(AgentModelUrl.value, (gltf) => {
        if (loadType == 1) {
          model = gltf;
          // 使用MeshStandardMaterial
        } else if (loadType == 3) {
          model = gltf;
        } else {
          model = gltf.scene;
        }
        model.scale.set(1, 1, 1);
        // 将模型沿着X轴旋转180°
        model.rotation.x = Math.PI;
        model.rotation.y = -Math.PI;
        model.traverse((node) => {
          if (node.isMesh) {
            node.material.transparent = true;
            node.material.opacity = 0.7; // 设置为半透明
            // 检查和调整纹理尺寸
            //  if (node.material.map) {
            //   adjustTextureSize(node.material.map);
            // }
          }
        });

        // 计算模型的尺寸
        const boundingBox = new THREE.Box3().setFromObject(model);
        const modelSize = new THREE.Vector3();
        const modelSizeText = boundingBox.getSize(new THREE.Vector3());
        boundingBox.getSize(modelSize);
        // 设置坐标轴长度为模型尺寸的倍数
        const axisLength = Math.max(modelSize.x, modelSize.y, modelSize.z);
        scene.add(model);
        // 使用 AxesHelper 显示坐标轴
        const axesHelper = new THREE.AxesHelper(axisLength);
        scene.add(axesHelper);
        // 加载字体并创建文本标签
        const fontLoader = new FontLoader();
        fontLoader.load('https://threejs.org/examples/fonts/helvetiker_regular.typeface.json', (font) => {
          const createTextLabel = (text, color, position) => {
            const textGeometry = new TextGeometry(text, {
              font: font,
              size: axisLength * 0.1,
              height: 0.01,
            });
            const textMaterial = new THREE.MeshBasicMaterial({ color: color });
            const textMesh = new THREE.Mesh(textGeometry, textMaterial);
            textMesh.position.copy(position);
            scene.add(textMesh);
          };

          // 创建X轴的文本标签
          createTextLabel('X', 0xff0000, new THREE.Vector3(axisLength, 0, 0));
          // 创建Y轴的文本标签
          createTextLabel('Y', 0x00ff00, new THREE.Vector3(0, axisLength, 0));
          // 创建Z轴的文本标签
          createTextLabel('Z', 0x0000ff, new THREE.Vector3(0, 0, axisLength));
        });
        //计算模型尺寸
        boundingBox.getSize(modelSize);
        const size = boundingBox.getSize(new THREE.Vector3());
        const cameraDistance = calculateCameraDistance(modelSize); // 根据模型尺寸计算相机距离
        const cameraFOV = calculateCameraFOV(modelSize); // 根据模型尺寸计算相机视野
        camera.position.set(0, 0, cameraDistance);
        camera.fov = cameraFOV;
        camera.far = 100000;
        camera.updateProjectionMatrix();
        // 添加灯光
        const directionalLight = new THREE.DirectionalLight(0xffffff, 2);
        directionalLight.position.set(0, 10, 10); // 将光源位置设置为离模型更近的位置
        directionalLight.target.position.set(0, 0, 0); // 光源的方向指向模型的中心
        // 左侧方向光
        const leftLight = new THREE.DirectionalLight(0xffffff, 0.5);
        leftLight.position.set(-1, 0, 0);
        // 右侧方向光  
        const rightLight = new THREE.DirectionalLight(0xffffff, 0.5);
        rightLight.position.set(1, 0, 0);
        // 添加点光源
        const pointLight = new THREE.PointLight(0xffffff, 1, 10);
        pointLight.position.set(0, 0, 10);
        // 添加控制器
        controls = new OrbitControls(camera, renderer.domElement);
        controls.minDistance = 1.6; // 设置相机的最小距离
        // controls.autoRotate = false
        // controls.enableRotate = false
        // controls.enablePan = false
        // 添加环境光
        const ambientLight = new THREE.AmbientLight(0xffffff, .5); // 增加强度值，例如 0.8
        // 添加平行光
        const parallelLight = new THREE.DirectionalLight(0xffffff, .6);
        parallelLight.position.set(10, -10, -15);
        scene.add(parallelLight, ambientLight, pointLight, leftLight, rightLight, directionalLight);
        // 添加地面网格
        const size2 = axisLength + 10;
        const divisions = 100;
        const gridHelper = new THREE.GridHelper(size2, divisions);
        gridHelper.rotation.x = Math.PI / 2;
        scene.add(gridHelper);
        // helperRotate(model)
        // 添加动画
        mixer = new THREE.AnimationMixer(model);
        const animations = gltf.animations;
        for (let i = 0; i < animations.length; i++) {
          const animation = animations[i];
          mixer.clipAction(animation).play();
        }
        // 更新相机的投影矩阵
        camera.updateProjectionMatrix();
        animate();
        loadingThree.value = false
      });
    }
  } catch (error) {
    console.error('Error initializing canvas:', error);
  }
};

const helperMove = (model) => {
  helperGizmo = gizmo(camera, renderer)
  helperGizmo.move()
  helperGizmo.setOrigin(centerCom)

  helperGizmo.on("move", angle => {
    controls.enabled = false
    model.position.y = angle.y;
    model.position.x = angle.x;
    model.position.z = angle.z;
  })
  helperGizmo.on("end-move", angle => {
    controls.enabled = true
  })
}
const helperRotate = (model) => {
  helperGizmo = gizmo(camera, renderer)
  helperGizmo.rotate()
  helperGizmo.setOrigin(model.position)
  helperGizmo.on("rotate", angle => {
    controls.enabled = false
    model.rotation.y = angle.y;
    model.rotation.x = angle.x;
    model.rotation.z = angle.z;
  })
  helperGizmo.on("end-rotate", angle => {
    controls.enabled = true
  })
}
//three.js动画
const animate = () => {
  requestAnimationFrame(animate);
  if (renderer) {
    renderer.render(scene, camera);
    if (helperGizmo && typeof helperGizmo.render === 'function') {
      helperGizmo.render();
    }
  }
};
//拖拽事件
const startDrag = (index, event) => {
  event.dataTransfer.setData('text', index.toString());
  event.dataTransfer.dropEffect = 'copy';
  selectedModel = deepCopy(sonModelList.value[index])
  selectedModel.data.agentKey = generateUniqueId('radar')
};
const loadModel = async (modelLink) => {
  loadingThree.value = true
  return new Promise((resolve, reject) => {
    let fileExtension = modelLink.split('.').pop().split('?')[0];
    let loadType
    if(!loader) {
      switch (fileExtension) {
        case 'obj':
          // 使用OBJLoader加载文件
          loader = new OBJLoader()
          loadType = 1
          break;
        case 'glb':
          loader = new GLTFLoader()
          loadType = 2
          break
        case 'gltf':
          loader = new GLTFLoader()
          loadType = 2
          break
        case 'fbx':
          // 使用FBXLoader加载文件
          loader = new FBXLoader()
          loadType = 3
          break;
        case 'FBX':
          // 使用FBXLoader加载文件
          loader = new FBXLoader()
          loadType = 3
          break;
        default:
          console.error('Unsupported file format');
      }
    }
    loader.load(modelLink, (gltf) => {
      // scene.add(gltf.scene)
      loadingThree.value = false
      resolve(gltf);
    }, 
    (progress) => {
      // 可选：处理加载进度
      console.log(`Loading model: ${(progress.loaded / progress.total * 100).toFixed(2)}%`);
    }, 
    (error) => {
      loadingThree.value = false;
      console.error('模型加载错误:', error);
      reject(error);
    });
  });
};

//感知范围集合创建
const createField = (position) => {
  // 创建感知范围集合的外边框盒子
  const fieldGeometry = new THREE.BoxGeometry(10, 10, 10);
  const fieldMaterial = new THREE.MeshBasicMaterial({
    color: 0x00ff00, // 边框颜色
    transparent: true,
    opacity: 0,
    side: THREE.BackSide, // 设置为背面显示
  });

  const fieldBox = new THREE.Mesh(fieldGeometry, fieldMaterial);
  fieldBox.name = 'Field'; // 设置感知范围集合的名称

  // 设置感知范围集合的位置为拖拽结束点的位置
  fieldBox.position.copy(position);

  // 创建感知范围集合的边框线
  const fieldEdges = new THREE.EdgesGeometry(fieldGeometry);
  const fieldLineMaterial = new THREE.LineBasicMaterial({ color: 0x000000 }); // 线的颜色
  const fieldLines = new THREE.LineSegments(fieldEdges, fieldLineMaterial);

  // 将边框线添加到场景中
  const fieldGroup = new THREE.Group();
  fieldGroup.add(fieldLines);

  return fieldGroup;
}
const generateRandomId = (length) => {
  const characters = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789';
  let randomId = '';

  for (let i = 0; i < length; i++) {
    const randomIndex = Math.floor(Math.random() * characters.length);
    randomId += characters.charAt(randomIndex);
  }

  return randomId;
}

const filterFunction = (o) => {
  if (o.object.name.includes("fields")) {
    return o.object
  } else {
    return null
  }
};
let filedAddI = 0
const drop = async (event) => {
  event.preventDefault();
  const raycaster = new THREE.Raycaster();
  const mouse = new THREE.Vector2();
  let fieldData
  mouse.x = (event.offsetX / renderer.domElement.clientWidth) * 2 - 1;
  mouse.y = -(event.offsetY / renderer.domElement.clientHeight) * 2 + 1;
  raycaster.setFromCamera(mouse, camera);
  intersects.length = 0; // Clear the intersects array
  raycaster.intersectObjects(scene.children, true, intersects);
  if (intersects.length > 0) {
    const position = intersects[0].point.clone();
    centerCom = position
    if (selectedModel.type == '2') {
      // 创建感知范围
      let agentCombination = createCircleCombination(new THREE.Vector3(0, 0, 0), 1)
      selectedModel.key = generateUniqueId('radra')

      // agentCombination.position.copy(position)
      selectedModel.data.smds[0].offsetx = position.x.toFixed(2)
      selectedModel.data.smds[0].offsety = position.y.toFixed(2)
      selectedModel.data.smds[0].offsetz = position.z.toFixed(2)
      // 检查拖拽结束点位对象是否包含感知范围集合
      const intersectedObjects = raycaster.intersectObjects(scene.children, true);
      const field = intersectedObjects.find(filterFunction);
      let fildKey = selectedModel.key + agentConfigArray[0].children[3].children.length
      if (field) {
        // 将感知范围的局部坐标转换为全局坐标
        // position.applyMatrix4(field.object.matrixWorld);
        // agentCombination.position.copy(position);
        field.object.add(agentCombination)
        for (let fI = 0; fI < agentConfigArray[0].children[3].children.length; fI++) {
          const fE = agentConfigArray[0].children[3].children[fI];
          if (fE.fieldModel) {
            if (fE.fieldModel == field.object.uuid) {
              fE.children.push({
                title: "感知范围" + agentConfigArray[0].children[3].children[fI].children.length,
                key: generateRandomId(16),
                data: selectedModel.data.smds[0],
                agentData: agentCombination
              })
            }
          }

        }
      } else {
        //创建感知范围集合的方法
        const fields = createField(position)
        fields.add(agentCombination)
        fields.name = 'fields' + filedAddI++
        scene.add(fields)
        intersects[0].object.userData.field = fields;
        //添加感知范围集合节点
        agentConfigArray[0].children[3].children.push({
          title: '感知范围集合' + agentConfigArray[0].children[3].children.length,
          key: fildKey,
          fieldModel: fields.uuid,
          children: [
            {
              title: selectedModel.name,
              key: selectedModel.key,
              agentData: agentCombination,
              data: selectedModel.data.smds[0],
              position: position,
            }
          ],
          fieldData: {
            fldmdkey: '',//agent键
            fldmdName: '感知范围集合' + agentConfigArray[0].children[3].children.length,//实体名称
            fldmdNameI18n: "Field",//实体名称i18n
            fldmdkwd: '',
            i18nLabels: [{
              uuid: "752B07DC-1578-7DD6-D759-F5DB87D10A04",
              transtgt: "fldmdNameI18n"
            }],
            offsetx: 1.0,
            offsety: 1.0,
            offsetz: 1.0,
            orient: 0,
            passive: true,
            smds: [{
              mode: 0,
              phyconf: 1,
              sensorCorePlugin: null,
              sensorCorePluginSettings: "",
              wave_hgtdiff_model: 0,
              pitch: 0,
              azimuth: 0,
              wave_hgtdiff_param1: 0,
              wave_hgtdiff_param2: 0,
              dpch: 155,
              dazm: 120,
              epsln: 0.00001,
              emgwpty: 0,
              sndwpty: 0,
              frqmean: 1000,
              frqvarn: 20,
              radius: 1,
              frqdist: null,
              frqdistcfg: "",
              ppgt_mdl: 0,
              gaingraph: 0,
              pwr_watts: 0,
              wavescale: 0,
              frqusage: 1,
              wavesndrcv: 0,
              silencegap: 200,
              fldid: '',
              modsig: '',
              stopSensingIn: 5000,
              multiplier: 1
            }]
          }
        })
        draggeControl.detach()
        // 创建一个TransformControls并将整个感知范围集合组合传递给它
        draggeControl.attach(fields);
        draggeControl.addEventListener('change', function () {
          onTransformChange(fields, 2);
        });
      }
      isAddAgent.value = true
      fldmdsConfig.value = reactive(agentConfigArray[0].children[3].children[agentConfigArray[0].children[3].children.length - 1].fieldData)
      fldmdsConfig.value.fieldModel = intersects[0].object.userData.field.uuid
      // addAgent.agentData = agentCombination
      expandedKeys.value.push(agentConfigArray[0].children[3].key)
      setTimeout(() => {
        expandedKeys.value.push(fildKey)
      }, 100);
      selectedKeys.value = [selectedModel.key + (agentConfigArray[0].children[3].children.length - 1)]
      dataNameShow.value = selectedModel.name
      selectedModel = null;
      isOODAofAxns.value = 4
    } else {
      //创建模型
      const gltf = await loadModel(selectedModel.link);
      gltf.scene.position.copy(position);
      // if (isSelected(selectedModelIndex.value)) {
      //计算模型尺寸
      gltf.scene.rotation.x = Math.PI / 2
      const boundingBox = new THREE.Box3().setFromObject(gltf.scene);
      const modelSize = new THREE.Vector3();
      boundingBox.getSize(modelSize);
      //设置坐标轴
      draggeControl.attach(gltf.scene); // 将圆形组合绑定到TransformControls
      scene.add(gltf.scene);
      // helperRotate(gltf.scene)
      selectedModel.key = generateUniqueId('agent')
      agentConfigArray[0].children[0].children.push({
        title: selectedModel.name,
        key: selectedModel.key,
        agentData: gltf.scene,
        data: selectedModel.data,
        position: position,
        link: selectedModel.link
      })
      for (let index = 0; index < agentConfigArray[0].children[0].children.length; index++) {
        const element = agentConfigArray[0].children[0].children[index];
        if (element.data.agentKey === selectedModel.data.agentKey) {
          addAgent = element.data
          break
        }
      }
      expandedKeys.value.push(agentConfigArray[0].children[0].key)
      selectedKeys.value = [selectedModel.key]
      isAddAgent.value = true
      addAgent.agentData = gltf.scene
      dataNameShow.value = selectedModel.name
      // addAgent = deepCopy(selectedModel.data)
      selectedModel = null;
      // selectedKeys.value.push(selectedModel.key)
    }
    renderer.render(scene, camera);
  }
};

//拖拽结束
const endDrag = (event) => {
  event.preventDefault();
  const index = parseInt(event.dataTransfer.getData('text'));
  if (!isNaN(index)) {
    // Handle dropping logic here
    // You can use the index to identify the dragged item
    console.log('Dropped item index:', index);
  }
};

//删除条令
const deleteDoc = (parent, index) => {
  deleteDoctrine({
    agentKey: route.query.agentKey,
    doctrineId: parent.children[index].key
  }).then(res => {
    if (res.code == 200) {
      message.success('删除成功！');
      //同步删除树节点中的数据
      expandedKeys.value = expandedKeys.value.filter(key => key !== parent.children[index].key);
      selectedKeys.value = selectedKeys.value.filter(key => key !== parent.children[index].key);
      //删除agentConfig中对应的数据
      agentConfig.doctrines.forEach(element => {
        if(element.doctSignature === parent.children[index].key) {
          agentConfig.doctrines.splice(index, 1);
        }
      });
      parent.children.splice(index, 1);
    }
  })
}

//删除行为树对应的btkey
const deleteTree = async (parent, index) => {
  let res = await deleteBehaviorTree(route.query.agentKey, parent.children[index].parameters.btKey)
  if (res.code == 200) {
    parent.children.splice(index, 1);
    console.log(parent)
    message.success('删除成功！')
  }
}

//保存通信协议栈
const saveProtocol = async () => {
  let varData = deepCopy(commStackConfig.value)
  varData.agentKey = route.query.agentKey
  getAllCommStack(route.query.agentKey).then(res => {
    if (res.data == '没有通信栈') {
      let data = {
        agentKey: route.query.agentKey,
        commStacks: [],
        refFrameEnginesSummary: []
      }
      // saveCommStackConfig().then(res=>{
      StackConfig(data, varData)
    } else {
      saveStack(varData)
    }
  })
}
//添加协议栈配置
const StackConfig = (data, vardata) => {
  saveCommStackConfig(data).then(res => {
    if (res.code == 200) {
      saveStack(vardata)
    }
  })
}

//增加/修改
const saveStack = (data) => {
  if (Array.isArray(data.bindActions)) {
    data.bindActions = data.bindActions.filter(action => action.actionKeyword);
  }

  // 清理 comStackLayers 中 pluginName 为空的对象
  if (Array.isArray(data.comStackLayers)) {
    data.comStackLayers = data.comStackLayers.filter(layer => layer.pluginName);
  }

  // 清理 refFrameMappings 中 refFrameEngine 为空的对象
  if (Array.isArray(data.refFrameMappings)) {
    data.refFrameMappings = data.refFrameMappings.filter(mapping => {
      // 如果 refFrameEngine 为空，过滤掉该对象
      if (!mapping.refFrameEngine) {
        return false;
      }

      // 如果 mappings 存在，清理其中 varKeyword 为空的对象
      if (Array.isArray(mapping.mappings)) {
        mapping.mappings = mapping.mappings.filter(map => map.varKeyword);
      }

      return true;
    });
  }

  if (data.commStackKey) {
    updateCommStack(data).then(res => {
      if (res.code == 200) {
        message.success('修改成功')
        // loadProtocol()
        agentDetailsPro(res.data) //更新目录
      } else {
        if (res.data.errors) {
          const resultString = res.data.errors
            .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
            .join('\n'); // 每个对象的字符串用换行符分隔

          message.error(resultString)
        } else {
          message.error(res.data)
        }

      }
    })
  } else {
    saveCommStack(data).then(res => {
      if (res.code == 200) {
        message.success('保存成功')
        // loadProtocol()
        agentDetailsPro(res.data) //更新目录
      } else {
        if (res.data.errors) {
          const resultString = res.data.errors
            .map(item => JSON.stringify(item)) // 或者使用模板字符串：`${item.name}, ${item.property1}, ${item.property2}`
            .join('\n'); // 每个对象的字符串用换行符分隔

          message.error(resultString)
        } else {
          message.error(res.data)
        }
      }
    })
  }
}

//目录渲染
const agentDetailsPro = (data) => {
  agentConfigArray[0].children[4].children = data.commStacks.map(element => ({
    key: element.commStackKey,
    title: '协议' + element.usage,
    parameters: reactive(element)
  }));
}

//加载当前协议栈
const loadProtocol = () => {
  getAllCommStack(route.query.agentKey).then(res => {
    if (res.code == 200) {
      commStackConfig.value = res.data
    }
  })
}

//删除通信栈协议
const deleteProtocol = (parent, index) => {
  // deleteCommStack(route.query.agentKey).then(res=>{
  //   if (res.code == 200) {
  //     parent.children.splice(0, 1);
  //     message.success('删除成功')
  //   }
  // })
  // console.log(parent,index,parent.children[index].key)
  deleteCommStackById(route.query.agentKey, parent.children[index].key).then(res => {
    if (res.code == 200) {
      parent.children.splice(index, 1);
      message.success('删除成功')
      loadProtocol()
    }
  })
}
//感知范围插件
const EngineOptions = ref([])
// 获取感知范围插件
const EngineFocus = () => {
  getPluginByType({ pluginType: 'sensorcluster' }).then(res => {
    if (res.code == 200) {
      EngineOptions.value = res.data.content
        .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo'))
        .map(e => {
          // 安全地访问 item.pluginObjectSetting.pluginNote
          const pluginNote = e.pluginObjectSetting?.pluginNote;
          const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;
          let label = '';
          if (pluginNote) {
            label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
          }
          if (pluginNoteI18n) {
            label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
          }
          label += e.pluginName;
          // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
          return {
            value: e.pluginName,
            label: label,
            data: e.pluginObjectSetting || {}
          };
        });
    }
  });
}
const sensorPluginChange = (value, data) => {
  if (!value) {
    data.dynSettings = '{}'
    return
  }
  const selectedItem = EngineOptions.value.find(item => item.value === value);
  data.sensorCorePluginSettings = JSON.stringify(selectedItem.data, null, 2);
  domainConfig.value.sensorCorePluginSettings = selectedItem.data.pluginSettings
}

const fldmdsOptions = ref([])
//感知范围集合插件
const fldmdsFocus = () => {
  getPluginByType({ pluginType: 'sensorfusionunit' }).then(res => {
    if (res.code == 200) {
      fldmdsOptions.value = res.data.content
        .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo'))
        .map(e => {
          // 安全地访问 item.pluginObjectSetting.pluginNote
          const pluginNote = e.pluginObjectSetting?.pluginNote;
          const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;
          let label = '';
          if (pluginNote) {
            label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
          }
          if (pluginNoteI18n) {
            label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
          }
          label += e.pluginName;
          // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
          return {
            value: e.pluginName,
            label: label,
            data: e.pluginObjectSetting || {}
          };
        });
    }
  });
}
const fldmdsChange = (value, data) => {
  if (!value) {
    data.sensorFusionUnitSettings = '{}'
    return
  }
  const selectedItem = fldmdsOptions.value.find(item => item.value === value);
  data.sensorFusionUnitSettings = JSON.stringify(selectedItem.data, null, 2);
}


//路径生成设置
const wayPonintsChange = (value, data) => {
  if (!value) {
    data.dynSettings = '{}'
    return
  }
  const selectedItem = pathOptions.value.find(item => item.value === value);
  data.wpsPathPlannerSettings = JSON.stringify(selectedItem.data, null, 2);
}

//增益图
const gaingraphOptions = ref([])
const gaingraphFocus = () => {
  getPluginByType({ pluginType: 'gaingraph' }).then(res => {
    if (res.code == 200) {
      gaingraphOptions.value = res.data.content
        .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 过滤掉以 lib 开头或以 foo 结尾的项
        .map(e => {
          // 安全地访问 item.pluginObjectSetting.pluginNote
          const pluginNote = e.pluginObjectSetting?.pluginNote;
          const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;
          let label = '[' + e.pluginObjectSetting.pluginIndex + ']';
          if (pluginNote) {
            label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
          }
          if (pluginNoteI18n) {
            label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
          }
          label += e.pluginName;
          // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
          return {
            value: e.pluginObjectSetting.pluginIndex,
            label: label,
          }
        });
    }
  })
}

//路径生成器
const pathOptions = ref([])
const pathFocus = () => {
  getPluginByType({ pluginType: 'pathplanner' }).then(res => {
    if (res.code == 200) {
      pathOptions.value = res.data.content
        .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 过滤掉以 lib 开头或以 foo 结尾的项
        .map(e => {
          // 安全地访问 item.pluginObjectSetting.pluginNote
          const pluginNote = e.pluginObjectSetting?.pluginNote;
          const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;
          let label = '[' + e.pluginObjectSetting.pluginIndex + ']';
          if (pluginNote) {
            label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
          }
          if (pluginNoteI18n) {
            label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
          }
          label += e.pluginName;
          // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
          return {
            value: e.pluginName,
            label: label,
            data: e.pluginObjectSetting
          }
        });
    }
  })
}

//传播模型
const ppgtOptions = ref([])
const ppgtFocus = () => {
  getPluginByType({ pluginType: 'propagator' }).then(res => {
    if (res.code == 200) {
      ppgtOptions.value = res.data.content
        .filter(e => !e.pluginName.startsWith('lib') && !e.pluginName.endsWith('foo')) // 过滤掉以 lib 开头或以 foo 结尾的项
        .map(e => {
          // 安全地访问 item.pluginObjectSetting.pluginNote
          const pluginNote = e.pluginObjectSetting?.pluginNote;
          const pluginNoteI18n = e.pluginObjectSetting?.pluginNoteI18n;
          let label = '[' + e.pluginObjectSetting.pluginIndex + ']';
          if (pluginNote) {
            label += ` (${pluginNote})`; // 如果 pluginNote 存在，则也添加到 label
          }
          if (pluginNoteI18n) {
            label += `(${pluginNoteI18n})`; // 如果 pluginNoteI18n 存在，则添加到 label
          }
          label += e.pluginName;
          // 假设如果 item.pluginObjectSetting 不存在则使用空对象 {}
          return {
            value: e.pluginObjectSetting.pluginIndex,
            label: label,
          }
        });
    }
  })
}

const agentCampChange = async (data) => {
  let res = await getCampByCampId({ campSig: data })
  if (res.code == 200) {
    agentConfig.agentCampName = res.data.campName
  }
}

//删除任务路径点
const delPointLine = (item, data, index) => {
  wayPonintsDataConfig.wps.splice(index, 1)
  //更新点绘制路径
  updateWaypointLine(wayPonintsDataConfig.wps)
}
//更新路径点
const updateWaypointLine = (data) => {
  if (data.length > 1) {
    //1.去除线//2.去除点
    viewers.entities.removeById(wayPonintsDataConfig.wayLineEntityID);
    for (const wayPI of wayPonintsDataConfig.wayPointsEntityId) {
      viewers.entities.removeById(wayPI);
    }
    //清空wayLineEntityID和wayLineEntityID
    wayPonintsDataConfig.wayLineEntityID = ''
    wayPonintsDataConfig.wayPointsEntityId = []

    //3.绘制点连线
    // 重新绘制点和连线
    if (data.length > 0) {
      const pointEntities = [];
      let lineCoordinates = [];

      data.forEach((point, idx) => {
        // 添加点实体
        const pointEntity = viewers.entities.add({
          position: Cesium.Cartesian3.fromDegrees(point.wpsCore[0], point.wpsCore[1]),
          point: {
            pixelSize: 10,
            color: Cesium.Color.BLUE,
            disableDepthTestDistance: Number.POSITIVE_INFINITY
          }
        });
        pointEntities.push(pointEntity.id);

        if (idx > 0) {
          // 添加连线
          lineCoordinates.push(Cesium.Cartesian3.fromDegrees(data[idx - 1].longitude, data[idx - 1].latitude));
          lineCoordinates.push(Cesium.Cartesian3.fromDegrees(point.longitude, point.latitude));
        }
      });

      if (lineCoordinates.length > 0) {
        // 添加连线
        const lineEntity = viewers.entities.add({
          polyline: {
            positions: lineCoordinates,
            width: 2,
            material: Cesium.Color.RED,
            depthFailMaterial: Cesium.Color.RED
          }
        });
        // 更新线实体ID
        wayPonintsDataConfig.wayLineEntityID = lineEntity.id;
      }

      // 更新点实体ID
      wayPonintsDataConfig.wayPointsEntityId = pointEntities;
    }
    canvasAddModel()
  } else {
    viewers.entities.removeById(wayPonintsDataConfig.wayLineEntityID);
    for (const wayPI of wayPonintsDataConfig.wayPointsEntityId) {
      viewers.entities.removeById(wayPI);
    }
    viewers.entities.removeById(wayPonintsDataConfig.modelEntity);
    wayPonintsDataConfig.isShowClear = false
    wayPonintsDataConfig.wps = []
    wayPonintsDataConfig.pointLon = null
    wayPonintsDataConfig.pointLat = null
    wayPonintsDataConfig.pointHei = null
    wayPonintsDataConfig.pointReferenceHei = null
    wayPonintsDataConfig.pointNumber = null
  }
}

//删除评估指标
const deleteEvaluation = (parent, index) => {
  deleteEval({
    agentKey: route.query.agentKey,
    evalId: parent.children[index].key
  }).then(res => {
    if (res.code == 200) {
      message.success('删除成功')
      parent.children.splice(index, 1);
    }
  })
}

//删除时空标注
const deleteTimeSpace = (parent, index) => {
  deleteTimeSpaceMark({
    agentKey: route.query.agentKey,
    tsmKey: parent.children[index].key
  }).then(res => {
    if (res.code == 200) {
      parent.children.splice(index, 1);
      message.success('删除成功')
    }
  })
}

let decoratorVis = ref(false)
let wayPonintVis = ref(false)
</script>

<!-- <style lang="less">
.three-container {
  width: 100%;
  height: 100%;
}

.agentManage .leftSilde .ant-tree {
  background: none !important;
  color: #fff !important;
}

.agentManage .leftSilde .ant-tree .ant-tree-treenode-disabled .ant-tree-node-content-wrapper {
  color: rgba(0, 0, 0, 0.25);
  cursor: not-allowed;
  color: #999;
}

.draggable-div {
  width: 100px;
  height: 100px;
  /* background-color: red; */
  border: 1px solid #f0f0f0;
  /* display: flex; */
  border-radius: 10px;
  cursor: pointer;
  margin-left: 20px;
  text-align: center;
}

.draggable-div:hover {
  transition: box-shadow 0.2s, border-color 0.2s;
  border-color: transparent;
  box-shadow: 0 1px 2px -2px rgba(0, 0, 0, 0.16), 0 3px 6px 0 rgba(0, 0, 0, 0.12), 0 5px 12px 4px rgba(0, 0, 0, 0.09);
}

.agentManage .leftSilde {
  /* width: 300px; */
  max-width: 37.5rem;
  border-right: 1px solid rgba(0, 0, 0, 0.12);
  display: inline-block;
  background: rgba(0, 0, 0, 0.5);
  text-align: left;
  position: absolute;
  top: 0;
  left: 0;
  z-index: 9;
  padding: 20px;
  max-height: 100%;
  overflow-y: auto;
}

.agentManage .leftSilde .ant-tree.ant-tree-directory .ant-tree-treenode:hover::before {
  background-color: #666 !important;
}

.agentManage .leftSilde .ant-tree.ant-tree-directory .ant-tree-treenode-selected:hover::before,
.ant-tree.ant-tree-directory .ant-tree-treenode-selected::before {
  background-color: #333 !important;
}

.agentManage .leftSilde .ant-tree.ant-tree-block-node .ant-tree-list-holder-inner .ant-tree-node-content-wrapper {
  display: flex;
  align-items: center;
}

.rightConfig {
  width: 70%;
  border-left: 1px solid rgba(0, 0, 0, 0.12);
  display: inline-block;
  height: 100%;
  background: #fff;
  padding: 20px;
  position: absolute;
  right: -20px;
  top: 0;
  overflow-y: auto;
}

.rightSilde {
  width: 20%;
  border-left: 1px solid rgba(0, 0, 0, 0.12);
  display: inline-block;
  height: 80%;
  background: #fff;
  padding: 20px;
  position: absolute;
  right: 0;
  top: 0;
  overflow-y: auto;
}

::-webkit-scrollbar {
  width: 10px;
}

::-webkit-scrollbar-track {
  background-color: rgba(0, 0, 0, 0.5);
  border-radius: 8px;
}

::-webkit-scrollbar-thumb {
  background-color: rgba(0, 0, 0, 0.5);
  border-radius: 8px;
  /* border: 2px solid #f5f5f5; */
}

.regionLine {
  border-bottom: 1px solid rgba(0, 0, 0, 0.12);
  padding-bottom: 24px;
}

* {
  box-sizing: border-box;
}

.bottomDrop {
  width: calc(100% + 20px);
  height: 125px;
  border-top: 1px solid rgba(0, 0, 0, 0.12);
  padding: 20px 0;
  display: flex;
  position: absolute;
  bottom: -50px;
  background-color: #fff;
  z-index: 10;
  overflow-x: auto;
  overflow-y: hidden;
}

.titleConfig {
  padding-left: 20px;
  font-size: 26px;
  font-weight: 600;
  padding-bottom: 20px;
}

.ant-collapse>.ant-collapse-item>.ant-collapse-header {
  align-items: center !important;
}

.controlClass {
  position: absolute;
  top: 0px;
  left: 37.5rem;
  z-index: 9;
  background-color: rgba(0, 0, 0, 0.4);
  overflow-x: auto;
  padding: 10px;
  max-width: calc(100% - 340px);
  display: flex;
  gap: 20px;
}

.agentManage .leftSilde .ant-tree .ant-tree-node-content-wrapper .ant-tree-iconEle {
  line-height: 1.25rem;
}

.controlClass .ant-btn-circle {
  display: flex !important;
  align-items: center !important;
  justify-content: center !important;
}

.tree-directory-tree .ant-tree.ant-tree-directory .ant-tree-treenode-selected:hover::before,
.ant-tree.ant-tree-directory .ant-tree-treenode-selected::before {
  background-color: rgba(0, 0, 0, 0.3) !important;
}

.uploadIcon .ant-upload-list-picture-card-container {
  background: rgba(0, 0, 0, 0.2) !important;
}

.full-modal {
  .ant-modal {
    max-width: 100%;
    top: 0;
    padding-bottom: 0;
    margin: 0;
  }

  .ant-modal-content {
    display: flex;
    flex-direction: column;
    height: calc(100vh);
  }

  .ant-modal-body {
    flex: 1;
  }
}

img {
  user-select: none;
  /* 禁止用户选择 */
  -webkit-user-drag: none;
  /* 禁止拖动 */
  -webkit-touch-callout: none;
  /* 禁止长按弹出菜单 */
  -webkit-user-select: none;
  /* 禁止用户选择（WebKit浏览器） */
  -moz-user-select: none;
  /* 禁止用户选择（Firefox） */
  -ms-user-select: none;
  /* 禁止用户选择（Internet Explorer/Edge） */
}
</style> -->
