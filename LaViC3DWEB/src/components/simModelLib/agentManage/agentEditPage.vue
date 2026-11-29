<template>
  <div class="agentEditPage" style="height: 100vh;position: relative;background: #fff;">
    <!-- 返回按钮 -->
    <div class="back-button-container" style="position: absolute; top: 10px; left: 20px; z-index: 1000;">
      <button  @click="handleGoBack" class="daisy-btn daisy-btn-circle daisy-btn-warning" title="返回">
        <i class="fas fa-arrow-left"></i>
      </button>
    </div>
    
    <div v-if="selectSubAgentModel || hasMultipleSelection" class="controlClass">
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
      <a-tooltip v-if="hasMultipleSelection">
        <template #title>X轴操作</template>
        <a-button shape="circle" @click="alignEntity('X')">
          <template #icon>
            <!-- <img style="width:1.4rem;" src="/img/X-op.svg" /> -->
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="hasMultipleSelection">

        <template #title>Y轴操作</template>
        <a-button shape="circle" @click="alignEntity('Y')">

          <template #icon>
            <!-- <img style="width:1.4rem;" src="/img/Y-op.svg" /> -->
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="hasMultipleSelection">
        <template #title>Z轴操作</template>
        <a-button shape="circle" @click="alignEntity('Z')">
          <template #icon>
            <!-- <img style="width:1.4rem;" src="/img/Z-op.svg" /> -->
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="hasMultipleSelection">
        <template #title>滚转轴操作</template>
        <a-button shape="circle" @click="alignEntity('roll')">
          <template #icon>
            <!-- <img style="width:1.4rem;" src="/img/X-A.svg" /> -->
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="hasMultipleSelection">

        <template #title>俯仰轴操作</template>
        <a-button shape="circle" @click="alignEntity('pitch')">

          <template #icon>
            <!-- <img style="width:1.4rem;" src="/img/Y-A.svg" /> -->
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="hasMultipleSelection">

        <template #title>方位轴操作</template>
        <a-button shape="circle" @click="alignEntity('yaw')">

          <template #icon>
            <!-- <img style="width:1.4rem;" src="/img/Z-A.svg" /> -->
          </template>
        </a-button>
      </a-tooltip>
      <a-tooltip v-if="hasMultipleSelection">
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
        @select="changeAgentTree" multiple @drop="onDrop" draggable expandAction="dblclick" block-node
        :tree-data="agentConfigArray">
        <template #switcherIcon="{ switcherCls }"><down-outlined :class="switcherCls" /></template>
        <!-- <template v-for="node in agentConfigArray[0].children" :key="node.key"></template> -->
        <template v-slot:vardefsIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/vardef.svg" />
        </template>
        <template v-slot:radarIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/radar.svg" />
        </template>
        <template v-slot:abstmodelIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/abstmodel.svg" />
        </template>
        <template v-slot:subagentsIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/subagents.svg" />
        </template>
        <template v-slot:dynamicsIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/dynamics.svg" />
        </template>
        <template v-slot:fencesIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/fences.svg" />
        </template>
        <template v-slot:missionPathIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/mission-path.svg" />
        </template>
        <template v-slot:poiIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/poi.svg" />
        </template>
        <template v-slot:oodaIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/ooda.svg" />
        </template>
        <template v-slot:treeIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/BehaviorTree.svg" />
        </template>
        <template v-slot:doctrine>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/Doctrine.svg" />
        </template>
        <template v-slot:CognitiveModel>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/CognitiveModel.svg" />
        </template>
        <template v-slot:Commstack>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/Commstack.svg" />
        </template>
        <template v-slot:evaluationIndicatorsIcon>
          <img style="width:1rem; vertical-align: middle; display: inline-block;" src="/img/agent/EvalIndex.svg" />
        </template>
        <template v-if="statusType == 'update'" #title="{ key: treeKey, title }">
          <a-dropdown :trigger="['contextmenu']">
            <div
              v-if="canShowContextMenu(treeKey)">
              {{ title }}
              <a-button v-if="statusType == 'update'" type="text" @click.stop="onContextMenuClick(treeKey)">
                <img style="width:1rem" src="/img/agent/add.svg" />
              </a-button>
            </div>
            <div v-else>{{ title }}</div>
            <template
              v-if="canShowContextMenu(treeKey)"
              #overlay>
              <a-menu v-if="statusType == 'update'" @click="({ key: menuKey }) => onContextMenuClick(treeKey, menuKey)">
                <a-menu-item
                  v-for="menu in getTreeContextMenuItems(treeKey)"
                  :key="menu.key"
                >{{ menu.label }}</a-menu-item>
              </a-menu>
            </template>
            <template v-else-if="isSubAgentTreeNode(treeKey)" #overlay>
              <a-menu @click="({ key: menuKey }) => addSubAgentOffset(treeKey, menuKey)">
                <a-menu-item key="1">添加子项配置</a-menu-item>
                <a-menu-item key="2">删除</a-menu-item>
              </a-menu>
            </template>
            <template
              v-else-if="canShowDeleteMenu(treeKey)"
              #overlay>
              <a-menu>
                <a-menu-item @click="clickRemove(treeKey, 1)" key="1">删除</a-menu-item>
              </a-menu>
            </template>
          </a-dropdown>
        </template>
      </a-directory-tree>
    </div>
    <div style="height: 100%;position: relative;z-index: 9;">
      <loading-outlined style="font-size: 30px;position: absolute;top: 48%;left: 50%;" v-show="loadingThree" />
      <div ref="container" v-if="route.query.type == 'Instagent' && isOODAofAxns != OODA_MODE.WAYPOINTS && isOODAofAxns != OODA_MODE.POI"
        class="three-container">
        <canvas ref="canvas" id="equip-model" style="height: 100%;width: 100%;" @drop="drop" @dragover.prevent></canvas>
      </div>
      <AgentEditMapPanel
        ref="wayPRef"
        :initPosition="initPosition"
        :isShowLabels="isShowLabels"
        @drop="mapDrop"
        @wayPointsLineData="wayPointsLineData"
        @initMapViewer="initMapViewer"
        @linePointData="linePointData"
      />
      <div v-if="isAddAgent" class="bottomDrop">
        <div v-for="(item, index) in sonModelList" :key="item.key" :style="index == 0 ? [{ marginLeft: 0 }] : ''"
          ref="draggableDiv" class="draggable-div" @dragstart="startDrag(index, $event)" @dragend="endDrag"
          draggable="true" @click="toggleModelAxis(index)">
          <img src="/img/agent/radar.svg" style="margin-top: 20px; display: block; margin-left: auto; margin-right: auto;" v-if="item.name == '感知范围集合'" alt="" srcset="">
          <img src="/img/agent/radarblack.svg" v-else alt="" style="margin-top: 25px; width: 24px; display: block; margin-left: auto; margin-right: auto;" srcset="">
          <p style="padding-top: 5px">{{ item.name }}</p>
        </div>
      </div>
    </div>
    <!--  -->
    <!-- 点击新增后的表单 -->
    <a-drawer width="40%" :mask="false" :title="configTitle"
      :visible="isMainDrawerVisible"
      @close="closeDrawer" :destroyOnClose="false">
      <!-- agent表单 -->
      <AgentEditAgentForm
        v-if="isOODAofAxns == OODA_MODE.AGENT"
        ref="formRef"
        v-model:newBusinessTypeName="newBusinessTypeName"
        :agentConfig="agentConfig"
        :agentRules="agentRules"
        :simPage="simPage"
        :selectcampList="selectcampList"
        :filteredAxnList="filteredAxnList"
        :businessTypeOptions="businessTypeOptions"
        :isUpdate="route.query.status === 'update'"
        :simulationModels="simulationModels"
        :uploadData="uploadData"
        :validateInput3="validateInput3"
        :changTreeNodeName="changTreeNodeName"
        :agentCampChange="agentCampChange"
        :businessTypeChange="businessTypeChange"
        :handleDeleteBusinessType="handleDeleteBusinessType"
        :filterSimulationModels="filterSimulationModels"
        :handleAddBusinessType="handleAddBusinessType"
        :handleUploadChange="handleUploadChange"
      />
      <!-- 通信协议栈 -->
      <a-form v-if="isOODAofAxns == OODA_MODE.PROTOCOL" :model="treeConfig" :label-col="{ style: { width: '160px', } }" name="basic"
        autocomplete="off">
        <protocolStack :protocolConfig="protocolConfig" :commStackConfig="commStackConfig"></protocolStack>
      </a-form>
      <AgentEditFldmdSetForm
        v-if="isOODAofAxns == OODA_MODE.FLDMD_SET"
        :fldmdsConfig="fldmdsConfig"
        :fldmRules="fldmRules"
        :fldmdsOptions="fldmdsOptions"
        :validatefldmdkwd="validatefldmdkwd"
        :changeFldmdPosition="changeFldmdPosition"
        :fldmdsFocus="fldmdsFocus"
        :fldmdsChange="fldmdsChange"
        :codeValuefldmdsConfigSettings="codeValuefldmdsConfigSettings"
      />
      <!-- 感知范围form表单 -->
      <AgentEditDomainForm
        v-if="isOODAofAxns == OODA_MODE.DOMAIN"
        v-model:decoratorVis="decoratorVis"
        :domainConfig="domainConfig"
        :domainRules="domainRules"
        :selectedKey="selectedKeys[0]"
        :EngineOptions="EngineOptions"
        :ppgtOptions="ppgtOptions"
        :gaingraphOptions="gaingraphOptions"
        :changeEmgwptyOrsndwpty="changeEmgwptyOrsndwpty"
        :EngineFocus="EngineFocus"
        :sensorPluginChange="sensorPluginChange"
        :codeValuedomainSettings="codeValuedomainSettings"
        :changeCirclePitch="changeCirclePitch"
        :changeCircleDazm="changeCircleDazm"
        :ppgtFocus="ppgtFocus"
        :gaingraphFocus="gaingraphFocus"
      />
      <!-- 任务路径表单 -->
      <AgentEditWaypointsForm
        v-if="isOODAofAxns == OODA_MODE.WAYPOINTS"
        v-model:wayPonintVis="wayPonintVis"
        :wayPonintsDataConfig="wayPonintsDataConfig"
        :wayPonintsDataConfigRules="wayPonintsDataConfigRules"
        :wayPointClounms="wayPointClounms"
        :validatewpsKeyword="validatewpsKeyword"
        :changeWayPointLine="changeWayPointLine"
        :drawLine="drawLine"
        :drawPoint="drawPoint"
        :pathOptions="pathOptions"
        :pathFocus="pathFocus"
        :wayPonintsChange="wayPonintsChange"
        :codeValuewayPonintsSettings="codeValuewayPonintsSettings"
      />
      <!-- 兴趣点POI -->
      <AgentEditPoiForm
        v-if="isOODAofAxns == OODA_MODE.POI"
        :pois="pois"
        :poisRule="poisRule"
        :isCheckPolygenPoint="isCheckPolygenPoint"
        v-model:geoJsonList="geoJsonList"
        :poiCoordinateList="poiCoordinateList"
        :validatePOIKeyWord="validatePOIKeyWord"
        :formNameChangeTreeName="formNameChangeTreeName"
        :changeDirection="changeDirection"
        :isDirection="isDirection"
        :changeWayPointLine="changeWayPointLine"
        :clearDraw="clearDraw"
        :drawPoint="drawPoint"
        :drawPoiArrow="drawPoiArrow"
        :addVardefs="addVardefs"
        :deleteVardefs="deleteVardefs"
        :uploadgeoJsonBefore="uploadgeoJsonBefore"
        :cliReomoveGeoJsonData="cliReomoveGeoJsonData"
      />
      <!-- 子实体表单 -->
      <div v-if="isOODAofAxns == OODA_MODE.SUBAGENT">
        <subagentsPage @formNameChangeTreeName="formNameChangeTreeName" @getChildAgentModelUrl="getChildAgentModelUrl"
          @changeChildAgentVol="changeChildAgentVol" :subagentsData="subagents" />
      </div>
      <!-- 子实体下的offset表单 -->
      <div v-if="isOODAofAxns == OODA_MODE.SUBAGENT_OFFSET">
        <subagentsOffset @changeSonEntityPosition="changeSonEntityPosition"
          @formNameChangeTreeName="formNameChangeTreeName" :childVolumeOffsets="childVolumeOffsetsConfig" />
      </div>
      <!-- 子实体下的offset表单 -->
      <div v-if="isOODAofAxns == OODA_MODE.MULTIPLE_SELECT">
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
          <a-button type="primary" v-if="isOODAofAxns == OODA_MODE.POI" @click="savePOIs" html-type="submit">保存</a-button>
          <!-- 保存行为树 -->
          <!-- <a-button type="primary" v-else-if="isOODAofAxns == 13" @click="savetree" html-type="submit">保存</a-button> -->
          <!-- 保存条令 -->
          <!-- <a-button type="primary" v-else-if="isOODAofAxns == 14" @click="addDoctrine" html-type="submit">保存</a-button> -->
          <!-- 通信协议栈保存 -->
          <a-button type="primary" v-else-if="isOODAofAxns == OODA_MODE.PROTOCOL" @click="saveProtocol" html-type="submit">保存</a-button>
          <!-- 认知模型 -->
          <!-- <a-button type="primary" v-else-if="isOODAofAxns == 16" @click="saveCognitiveModel"
            html-type="submit">保存</a-button> -->
          <!-- 总体保存 -->
          <a-button type="primary" v-else-if="isOODAofAxns != OODA_MODE.MULTIPLE_SELECT" @click="saveComData" html-type="submit"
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
    <treeBehavior v-if="isOODAofAxns == OODA_MODE.BEHAVIOR_TREE" :isOODAofAxns="isOODAofAxns" :treeConfig="treeConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- 条令 -->
    <doctrineForm v-if="isOODAofAxns == OODA_MODE.DOCTRINE" :axnList="filteredAxnList" :campId="agentConfig.agentCamp"
      :subagentsData="agentConfigArray[0].children[0].children" :agentJetdsCodes="agentConfig.agentJetdsCodes"
      :doctrineFormData="doctrineFormData" :isOODAofAxns="isOODAofAxns" @closeDrawerForm="closeDrawer"
      @saveMenu="saveMenu">
    </doctrineForm>
    <!-- 动作指令 -->
    <actionCommand v-if="isOODAofAxns == OODA_MODE.ACTION" :isOODAofAxns="isOODAofAxns" :agentAxnsConfig="agentAxnsConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- ooda -->
    <BehaviorOODA v-if="isOODAofAxns == OODA_MODE.OODA" :isOODAofAxns="isOODAofAxns" :oodaConfig="oodaConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- 参数配置 -->
    <vardefsSave v-if="isOODAofAxns == OODA_MODE.VARDEFS" :isOODAofAxns="isOODAofAxns" :vardefsData="vardefsConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- 认知模型 -->
    <CognitiveModel v-if="isOODAofAxns == OODA_MODE.COGNITIVE" :isOODAofAxns="isOODAofAxns" @closeDrawerForm="closeDrawer"
      @saveMenu="saveMenu" :cognitiveConfig="cognitiveConfig" />
    <!-- 时空标注 -->
    <SpaceTimeAnnotation v-if="isOODAofAxns == OODA_MODE.SPACE_TIME" :isOODAofAxns="isOODAofAxns" :tsmarksConfig="tsmarksConfig"
      @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
    <!-- 动力学表单 -->
    <dynamicsDrawerForm v-if="(isOODAofAxns == OODA_MODE.DYNAMICS_COMMON || isOODAofAxns == OODA_MODE.DYNAMICS)" :isOODAofAxns="isOODAofAxns"
      @dynamicSubmit="dynamicSubmit" @closeDrawerForm="closeDrawer" :selectedKeys="selectedKeys"
      :agentTreeData="agentConfigArray[0].children[2]" :agentConfig="agentConfig" />
  </div>
  <!-- 评估指标 -->
  <evaluationIndicators v-if="isOODAofAxns == OODA_MODE.EVAL_INDEX" :isOODAofAxns="isOODAofAxns" :evalIndexesConfig="evalIndexesConfig"
    @closeDrawerForm="closeDrawer" @saveMenu="saveMenu" />
</template>

<script setup name="agentEditPage">

import { ref, onMounted, computed, reactive, watch, createVNode, nextTick, onUnmounted, onDeactivated, defineComponent } from 'vue';
import * as THREE from 'three';
import { GLTFLoader } from "three/examples/jsm/loaders/GLTFLoader.js"//gltf/glb模型加载
import { DRACOLoader } from 'three/examples/jsm/loaders/DRACOLoader.js';  //解压缩
import { OBJLoader } from 'three/examples/jsm/loaders/OBJLoader.js';
import { FBXLoader } from 'three/examples/jsm/loaders/FBXLoader.js';
import { OrbitControls } from 'three/examples/jsm/controls/OrbitControls.js';//控制器
import { DragControls } from "three/examples/jsm/controls/DragControls.js"; //拖拽控件
import { TransformControls } from "three/examples/jsm/controls/TransformControls.js"; //可视化平移控件
// import { TrackballControls } from 'three/examples/jsm/controls/TrackballControls'; //轨迹球
// import { CanvasTexture, SpriteMaterial, Sprite } from 'three';
// import { gizmo } from "three-gizmo";
import deepCopy from '/public/js/deepCopy.js';//深拷贝
// import axios from 'axios'
import { message, Modal } from 'ant-design-vue';
import { DownOutlined, ExclamationCircleOutlined, CloseOutlined, InfoCircleTwoTone, LoadingOutlined } from '@ant-design/icons-vue';
import { useRoute, useRouter } from 'vue-router';

import {
  getAllEval, getTimeSpaceMark, deleteTimeSpaceMark, deleteAction, getAllDoctrine, getAction, getAllOODAData, deleteOODAData, deleteWps, deleteEval,getAllSmdComponent,
  getCampByCampId, deleteCommStackById, saveCommStackConfig, getAllCommStack, updateCommStack, saveCommStack, getBehaviorTree, deleteDoctrine,saveScForAgent,
   deleteBehaviorTree, getAgentById, editAgentsData, deleteAgentPOIs, getAllVariable, deleteVariable,getAllAgents,
  updatePoi, savePoi, selectAllModel, getIconTypeList, getAllCamp, getPluginByType
} from '../../../utils/api.js';

import { copyAgentModel,isNameExist, setActionOrder, setVariableOrder, setOODAOrder,saveBusinessType ,deleteBusinessType, queryBusinessType} from '../../../utils/cesium.js';

import AgentEditMapPanel from './AgentEditMapPanel.vue'
import vardefsSave from './vardefsSave.vue';//参数表单
// import domainForm from './domainForm.vue';//感知范围
import doctrineForm from './doctrineForm.vue';//条令

// import treeBtndsVue from './treeBtnds.vue';//行为树表单
import subagentsPage from './subagentsPage.vue';//子实体表单组件
import dynamicsDrawerForm from './dynamicsDrawerForm.vue';//动力学组件
import subagentsOffset from './subagentsOffset.vue';//子实体下偏移量的表单
import multipleCheckEntity from './multipleCheckEntity.vue';//子实体下的偏移量多选时的表单
import multipleEntityYawRoll from './multipleEntityYawRoll.vue';//子实体下的偏移量多选时的表单
import protocolStack from './protocolStack.vue';//协议栈
import CognitiveModel from './CognitiveModel.vue' //认知模型
import BehaviorOODA from './BehaviorOODA.vue' //ooda
import SpaceTimeAnnotation from './spaceTimeAnnotation.vue';//时空标注
import evaluationIndicators from './evaluationIndicators.vue';//评估指标
import actionCommand from './actionCommand.vue'
import treeBehavior from './treeBehavior.vue' //行为树
import AgentEditAgentForm from './AgentEditAgentForm.vue'
import AgentEditFldmdSetForm from './AgentEditFldmdSetForm.vue'
import AgentEditDomainForm from './AgentEditDomainForm.vue'
import AgentEditWaypointsForm from './AgentEditWaypointsForm.vue'
import AgentEditPoiForm from './AgentEditPoiForm.vue'
import { OODA_MODE, getAgentRules, getFldmRules, getPoisRule, getDomainRules, getWayPonintsDataConfigRules } from './constants/agentConfig.js';
import { useAgentForm } from './composables/useAgentForm.js';
import { useAgentEditMap } from './composables/useAgentEditMap.js'
import { useI18n } from "vue-i18n";
import { useStore } from 'vuex';
// import axiosInstance from '../../utils/http';
const statusType = ref('update')
const store = useStore(); // 获取 Vuex store 实例


let createFilterValue = ref('1')
// const baseURL = axiosInstance.defaults.baseURL;
const { t } = useI18n();
const route = useRoute()
const router = useRouter()
const { isOODAofAxns, isAddAgent, configTitle, isMainDrawerVisible } = useAgentForm();
let isNameExistStatus = ref(true)



let wayPRef = ref(null)
const formRef = ref(null)
let multipleCheck = ref(null)
let multipleCheckYaw = ref(null)
const container = ref(null);
let multipleType = ref(1)
const draggableDiv = ref(null);
let cognitiveConfig = ref([])
let simPage = ref(null)
//感知范围
let domainRules = getDomainRules()
//显示新增选择动力学类型的弹窗
let showAddDynamics = ref(false);
//选择的添加的动力学类型
let addDynamicsType = ref('');

let agentRules = getAgentRules(t, isNameExistStatus)

// 业务类型管理
const businessTypeOptions = ref([]);
const newBusinessTypeName = ref('');
const businessTypeInputRef = ref(null);

//获取到业务类型
const loadBusinessTypeOptions = async () => {
  try {
    const res = await queryBusinessType({ typeTag: 'Agent' });
    if (res.code === 200) {
      const list = res.data
      businessTypeOptions.value = list.map(it => ({
        value: it.typeSig,
        label: it.typeName,
      }));
    } else {
      message.error(res.message || '获取装备类型失败');
    }
  } catch (err) {
    console.log(err);
    message.error('获取装备类型失败');
  }
};

const businessTypeChange = (val) => {
  agentConfig.businessType = val;
};

const handleAddBusinessType = async () => {
  const name = (newBusinessTypeName.value || '').trim();
  if (!name) {
    message.error('请输入类型名称');
    return;
  }
  try {
    const res = await saveBusinessType({ typeName: name,typeTag: 'Agent' });
    if (res.code === 200) {
      message.success('添加成功');
      newBusinessTypeName.value = '';
      await loadBusinessTypeOptions();
      nextTick(() => {
        if (businessTypeInputRef.value?.focus) businessTypeInputRef.value.focus();
      });
    } else {
      message.error(res.message || '添加失败');
    }
  } catch (err) {
    console.log(err);
    message.error('添加失败');
  }
};

const handleDeleteBusinessType = async (opt) => {
  if (!opt?.value) return;
  try {
    const res = await deleteBusinessType({ businessTypeSig: opt.value });
    if (res.code === 200) {
      message.success('删除成功');
      if (agentConfig.businessType === opt.value) {
        agentConfig.businessType = null;
      }
      await loadBusinessTypeOptions();
    } else {
      message.error(res.message || '删除失败');
    }
  } catch (err) {
    console.log(err);
    message.error('删除失败');
  }
};

onMounted(() => {
  loadBusinessTypeOptions();
});

//兴趣点poi
let poisRule = getPoisRule(t)

//感知范围集合rules
let fldmRules = getFldmRules(t)
//任务路径
let wayPonintsDataConfigRules = getWayPonintsDataConfigRules(t)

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
let AgentModelUrl = ref('')
let draggeControl

let initPosition = ref([113.262993525957, 23.3769636, 0])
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
// 上传组件引用和数据
const customUploadRef = ref(null);
const uploadData = ref({
  thumbnailData: null,
  mapIconData: null,
  modelUrlData: null
});
let _centerCom
let renderer, camera, scene, controls, mixer, animationId;
let intersects = [];
let selectcampList = ref([])
// 维护性优化：集中管理树节点右键菜单定义，保证模板逻辑单一
const TREE_CONTEXT_MENU_MAP = Object.freeze({
  '9-1': [{ key: '1', label: '新增动作/指令' }],
  '10-1': [{ key: '2', label: '新增感知行为' }],
  '8-1': [{ key: '3', label: '新增参数' }],
  '3-1': [{ key: '10', label: '新增动力学' }],
  '6-1': [{ key: '4', label: '新增兴趣点（POI）' }],
  '7-1': [{ key: '5', label: '新增约束围栏' }],
  '5-1': [{ key: '6', label: '新增任务路径' }],
  '4-1': [{ key: '14', label: '新增感知范围' }],
  '1-1': [{ key: '7', label: '新增子实体' }],
  '11-1': [{ key: '8', label: '新增树' }],
  '12-1': [{ key: '9', label: '新增条令' }],
  '13-1': [{ key: '13', label: '新增协议' }],
  '15-1': [{ key: '15', label: '新增时空标注' }],
  '16-1': [{ key: '16', label: '新增评估指标' }]
});
const TREE_MENU_KEYS = new Set(Object.keys(TREE_CONTEXT_MENU_MAP));
const TREE_DELETE_BLOCKLIST = new Set(['2-1', '10-1', '1-1', '5-1', '4-1', '3-1', '6-1', '8-1', '9-1', '7-1', '11-1', '12-1', '15-1', '16-1']);
const normalizeTreeKey = (treeKey) => (typeof treeKey === 'string' ? treeKey : '');
const canShowContextMenu = (treeKey) => TREE_MENU_KEYS.has(normalizeTreeKey(treeKey));
const getTreeContextMenuItems = (treeKey) => TREE_CONTEXT_MENU_MAP[normalizeTreeKey(treeKey)] || [];
const isSubAgentTreeNode = (treeKey) => normalizeTreeKey(treeKey).startsWith('1-1-');
const canShowDeleteMenu = (treeKey) => {
  const safeKey = normalizeTreeKey(treeKey);
  return !!safeKey && !TREE_DELETE_BLOCKLIST.has(safeKey) && !isSubAgentTreeNode(safeKey) && !canShowContextMenu(safeKey);
};
//树形结构
let agentConfigArray = reactive([
  {
    title: 'Untitled Agent',
    key: '',
    formDataNode: {},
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
// {
//   title: '操作',
//   dataIndex: 'operation',
//   key: 'operation',
// },
  // {
  //   title: '序号',
  //   dataIndex: 'number',
  //   key: 'number',
  // },
];


let selectedKeys = ref([]) //左侧树形结构树结构选择的key
const hasMultipleSelection = computed(() => selectedKeys.value.length > 1) // 维护性优化：集中多选判定，减少模板重复条件
let expandedKeys = ref([]) //左侧树形结构展开的值
//添加agent需要用到的数据
let addAgent = reactive({})
//动作显示参数
let agentAxnsConfig = reactive({})
const createDefaultSubagents = () => reactive({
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
let subagents = createDefaultSubagents()
let childVolumeOffsetsConfig = reactive({})
//agent参数
let agentConfig = reactive({
  locatableDynamics: [],
  agentCamp: 'NPC',
  agentCampName: '',
  businessType: null,
  agentJetdsCodes: [],
  freelanceable: false,
  operatable: false,
  locatable: false,
  missionable: false,
  navigatable: false,
})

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
// 规范化 GeoJSON 坐标用于模板渲染，兼容 Point/MultiPoint/Polygon/MultiPolygon
const poiCoordinateList = computed(() => {
  const geo = pois.value?.poiGeoJSON;
  if (!geo || !Array.isArray(geo.features) || geo.features.length === 0) return [];
  const geometry = geo.features[0]?.geometry || {};
  const type = geometry.type;
  const coords = geometry.coordinates;
  const padTripleCopy = (p) => {
    const lon = Number(p?.[0] ?? 0);
    const lat = Number(p?.[1] ?? 0);
    const hei = p?.[2] != null ? Number(p[2]) : Number(pois.value?.height ?? 0);
    return [lon, lat, hei];
  };
  if (!coords) return [];
  switch (type) {
    case 'Point': {
      const feats = Array.isArray(geo.features) ? geo.features.filter(f => f?.geometry?.type === 'Point') : [];
      if (feats.length > 0) {
        return feats.map(f => padTripleCopy(f.geometry.coordinates));
      }
      const lon = coords?.[0] ?? pois.value?.longitude ?? 0;
      const lat = coords?.[1] ?? pois.value?.latitude ?? 0;
      const hei = coords?.[2] ?? pois.value?.height ?? 0;
      return [[Number(lon), Number(lat), Number(hei)]];
    }
    case 'MultiPoint': {
      const list = Array.isArray(coords?.[0]) && Array.isArray(coords?.[0]?.[0]) ? coords[0] : coords;
      return Array.isArray(list) ? list.map(padTripleCopy) : [];
    }
    case 'Polygon': {
      const ring = Array.isArray(coords) ? (coords[0] || []) : [];
      return ring.map(padTripleCopy);
    }
    case 'MultiPolygon': {
      const ring = Array.isArray(coords) ? (coords[0]?.[0] || []) : [];
      return ring.map(padTripleCopy);
    }
    default:
      return [];
  }
});
//感知范围集合相关配置
let fldmdsConfig = ref({})
//任务路径配置
let wayPonintsDataConfig = reactive({
  isFormDisabled: false
})
let wayPointsIndex = ref(null)
const mapApi = useAgentEditMap({
  store,
  message,
  Modal,
  createVNode,
  ExclamationCircleOutlined,
  t,
  OODA_MODE,
  wayPRef,
  initPosition,
  agentConfig,
  agentConfigArray,
  selectedKeys,
  expandedKeys,
  isAddAgent,
  isOODAofAxns,
  dataNameShow,
  wayPonintsDataConfig,
  wayPointsIndex,
  pois,
  isCheckPolygenPoint,
  findTreePOis: (...args) => findTreePOis?.(...args),
  getItemByKey: (key) => itemMap?.get?.(key),
  AgentModelUrl,
  deepCopy,
  generateUniqueId,
  getSelectedModel: () => selectedModel,
  clearSelectedModel: () => { selectedModel = null }
})

const {
  poiLabels,
  handleModeChange,
  handleSelectPoiNode,
  handleSelectWaypointsNode,
  initMapViewer,
  wayPointsLineData,
  linePointData,
  uploadgeoJsonBefore,
  clearDraw,
  drawLine,
  drawPoint,
  drawPoiArrow,
  changeWayPointLine,
  cliReomoveGeoJsonData,
  mapDrop,
  changeDirection,
  isDirection,
  forLoopAgenWayPointChangeColor,
  forLoopAgenPoiChangeColor,
  canvasAddModel,
  updateWaypointLine,
  updateEntityLabelText,
  removeEntityById,
  hasViewer
} = mapApi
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
// 处理上传组件数据变化
const handleUploadChange = (data) => {
  uploadData.value = data;
  // 更新智能体配置数据，构建完整的 model 对象
  if (data.thumbnailData || data.mapIconData || data.modelUrlData) {
    if (!agentConfig.model) {
      agentConfig.model = {};
    }
    
    if (data.thumbnailData) {
      agentConfig.model.thumbnail = data.thumbnailData;
    }
    if (data.mapIconData) {
      agentConfig.model.mapIconUrl = data.mapIconData;
    }
    if (data.modelUrlData) {
      agentConfig.model.dimModelUrls = data.modelUrlData;
    }
  }
};

let simulationModels = ref([])

// 仿真模型搜索过滤函数
const filterSimulationModels = (input, option) => {
  if (!input) return true;
  
  // 通过 option.value 找到对应的模型数据
  const model = simulationModels.value.find(m => m.agentKey === option.value);
  if (!model) return false;
  
  // 在模型名称中搜索
  return model.agentName.toLowerCase().indexOf(input.toLowerCase()) >= 0;
};

// 计算属性获取到动作指令的列表数据
const filteredAxnList = computed(() => {
  return agentConfigArray[0].children.find(child => child.type === '9');
});

watch(isOODAofAxns, (newOODA, oldOODA) => {
  // 处理 isOODAofAxns 变化
  if (newOODA === OODA_MODE.DOMAIN) {
    ppgtFocus()
    gaingraphFocus()
  } else if (newOODA === OODA_MODE.WAYPOINTS) {
    nextTick(() => {
      wayPRef.value.loadWayPoint('wayPoint')
    })
    //加载插件列表
    pathFocus()
  } else if (newOODA === OODA_MODE.POI) {
    nextTick(() => {
      handleModeChange(newOODA, oldOODA)
    })
  }

  if (newOODA !== OODA_MODE.POI) poiLabels.value = []

  if (newOODA !== OODA_MODE.WAYPOINTS && newOODA !== OODA_MODE.POI && (oldOODA === OODA_MODE.POI || oldOODA === OODA_MODE.WAYPOINTS)) {
    nextTick(() => {
      THREE.Object3D.DEFAULT_UP = new THREE.Vector3(0, 0, 1);
      initCanvasModal()
    })
  }
  if (newOODA !== OODA_MODE.SUBAGENT_OFFSET && selectedKeys.value.length < 2 && selectSubAgentModel) {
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
  simPage.value = route.query.simPage
  getAgentList()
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
  // 停止动画循环
  if (animationId) {
    cancelAnimationFrame(animationId);
    animationId = null;
  }
  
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

// 组件停用时（keep-alive 缓存时）
onDeactivated(() => {
  // 重置抽屉状态，确保在页面切换时关闭抽屉
  isOODAofAxns.value = 0;
});

// 返回到 mineModelList 页面并保留筛选状态
const handleGoBack = () => {
  const returnTo = route.query.returnTo
  if (typeof returnTo === 'string' && returnTo) {
    sessionStorage.removeItem('navigationSource');
    router.push(returnTo);
    return
  }

  sessionStorage.setItem('navigationSource', 'agentEditPage');
  console.log('从agentEditPage返回到mineModelList，保留筛选状态');

  router.push({ path: '/mineModelList' });
};

//获取到所有的仿真模型
const getAgentList = () => {
  getAllAgents({
        pageNum: 1,
        findUserId: '',
        pageSize: 9999,
    }).then(res => {
        if(res.code === 200) {
          simulationModels.value = res.data.content
          //循环去掉当前的agent
          for(let i = 0; i < simulationModels.value.length; i++) {
            if(simulationModels.value[i].agentKey === route.query.agentKey) {
              simulationModels.value.splice(i, 1)
              break
            }
          }
        }else{
            message.error(res.message)
        }
    })
}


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
      if (res.code === 200) {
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

const changeFilter = () => {
  perceptionList.value = []
  getPerceptionList()
}

//获取到感知组件list
const getPerceptionList = () => {
  let userName = sessionStorage.getItem('userName')
  getAllSmdComponent({
    pageNum: 1,
    pageSize: 99999,
    createdBy: createFilterValue.value === '1' ? userName : ''
  }).then(res => {
    if (res.code === 200) {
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
    let dynamicNode = node.children.find(item => item.key === type);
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
  if (addDynamicsType.value === 'taskDynamics') {
    addDynamicNode('taskDynamics', '任务动力学');
    agentConfig.missionable = true
  } else if (addDynamicsType.value === 'positionDynamics') {
    addDynamicNode('positionDynamics', '位置动力学');
    agentConfig.locatable = true
  } else if (addDynamicsType.value === 'guidanceDynamics') {
    addDynamicNode('guidanceDynamics', '制导动力学');
    agentConfig.navigatable = true
  } else if (addDynamicsType.value === 'rojectileDynamics') {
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
    if (res.code === 200) {
      selectcampList.value = res.data
    }
  })
}

//获取到地图类型list
const getMapIcon = () => {
  getIconTypeList().then(res => {
    if (res.code === 200) {
      mapIconTypeList.value = res.data
    }
  })
}

//点击改变选择的三维模型
const changeModelUrlSlim = () => {
  for (const item of modelUrlList.value) {
    if (item.sig === agentConfig.modelUrlSlim) {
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
    if (res.code === 200) {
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
  const { parent } = findNodeAndParent(agentConfigArray, key);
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
    // verticalChild = child.children.find(subChild => subChild.name.includes('vertical'));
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
  const { parent } = findNodeAndParent(agentConfigArray, key);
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
  if (poisData.poiPoint.length === 0 && !poisData.poiGeoJSON.features) {
    message.error('请设置poi兴趣点的位置！')
    return
  }
  if (poisData.poiName === '') {
    message.error('请填写poi名称！')
    return
  }
  poisData.poiKeyword = poisData.poiName
  poisData.poiNameI18n = poisData.poiName
  delete poisData.wayPointsEntityId
  for (const poiV of poisData.poiVarDefs) {
    if ((poiV.varType === 'Number' || poiV.varType === 'Integer') && Array.isArray(poiV.varDefault)) {
      poiV.varDefault = poiV.varDefault.map(v => {
        if (typeof v === 'number') return v
        if (v === '' || v === null || v === undefined) return v
        const n = Number(v)
        if (Number.isNaN(n)) return v
        return n
      })
    }
    if (poiV.varSchema === '') {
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

  if (poisData.poiKey === '') {
    delete poisData.poiKey

    savePoi(poisData).then(res => {
      if (res.code === 200) {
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
      if (res.code === 200) {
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

 

//点击切换控制器的type
const checkControlType = (type) => {
  draggeControl.space = 'world';
  draggeControl.setMode(type);
}

//改变选中的子实体的位置和角度
const changeSonEntityPosition = (data, type) => {
  // selectSubAgentModel
  let entity = scene.getObjectByProperty('uuid', data.entityUUID);
  if (type === 1) {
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
  if (type === 'X' || type === 'Y' || type === 'Z') {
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
  const modelUrl = resolveModelUrlBySig(targetItem.parameters.childAgentUrl);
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
      if (num === 1) {
        if (childVolumeOffsetsConfig.entityUUID) {
          if(selectSubAgentModel) {
            if (childVolumeOffsetsConfig.entityUUID === selectSubAgentModel.uuid) {
              childVolumeOffsetsConfig.offsetx0 = Number(scene.position.x).toFixed(7)
              childVolumeOffsetsConfig.offsety0 = Number(scene.position.y).toFixed(7)
              childVolumeOffsetsConfig.offsetz0 = Number(scene.position.z).toFixed(7)
            }
          }
        }
      } else {
        if (fldmdsConfig.value.fieldModel === scene.uuid) {
          fldmdsConfig.value.offsetx = Number(scene.position.x).toFixed(7)
          fldmdsConfig.value.offsety = Number(scene.position.y).toFixed(7)
          fldmdsConfig.value.offsetz = Number(scene.position.z).toFixed(7)
        }
      }
      break;
    case 'rotate':
      if (num === 1) {
        if (childVolumeOffsetsConfig.entityUUID) {
          if(selectSubAgentModel) {
            if (childVolumeOffsetsConfig.entityUUID === selectSubAgentModel.uuid) {
              // 执行旋转操作
              childVolumeOffsetsConfig.offsetpitch0 = THREE.MathUtils.radToDeg(scene.rotation.y).toFixed(7);
              childVolumeOffsetsConfig.offsetroll0 = THREE.MathUtils.radToDeg(scene.rotation.x).toFixed(7);
              childVolumeOffsetsConfig.offsetyaw0 = THREE.MathUtils.radToDeg(scene.rotation.z).toFixed(7);
            }
          }
        }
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
  if (menuKey === '2') {
    clickRemove(treeKey, 1)
  } else {
    addOffsetFunction(treeKey)
  }
}

//递归agentConfigArray寻找key为selectTreeNodeKey的节点，修改其title
const findTreeName = (data, name) => {
  data.forEach(item => {
    if (item.key === selectedKeys.value[0]) {
      item.title = name
      if (pois.value.wayPointsEntityId) {
        updateEntityLabelText(pois.value.wayPointsEntityId, name)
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
    const modelUrl = resolveModelUrlBySig(targetItem.parameters.childAgentUrl);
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
  const targetChild = agentConfigArray[0].children.find(child => child.type === value);
  targetChild.children = []
  if (value === '15') {   //时空标注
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
  } else if (value === '11') {  //行为树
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
  } else if (value === '12') { //条令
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
  } else if (value === '9') {//动作/指令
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
            title: element.axnNameI18n,
            parameters: reactive(element)
          })
        }
      }
    })
  } else if (value === '10') { //ooda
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
  } else if (value === '8') { // 参数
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
  } else if (value === '16') { // 评估指标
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
    if (res.code === 200) {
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
    if (res.code === 200) {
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
    if (res.code === 200) {
      parent.children.splice(index, 1);
      message.success('删除成功！')
    }
  })
}

//点击删除
const clickRemove = (treeKey) => {
  // 调用递归函数查找节点及其父节点
  const { node, parent, index } = findNodeAndParent(agentConfigArray, treeKey);
  const removedNodeKey = node?.key;
  const isRemovingSelectedSubagent = !!removedNodeKey && selectedKeys.value.includes(removedNodeKey) && parent?.key === '1-1';
  // console.log(parent,'删除')
  if (node) {
    // 在这里使用节点的全部数据
    if (node.agentData) {
      node.agentData.parent.remove(node.agentData); // 从场景中移除对象
      draggeControl.detach()
    }
    // 从父节点的 children 数组中删除该节点
    if (parent && index >= 0) {
      if (parent.key === '6-1') {
        if (parent.children[index].parameters.poiKey === '') {
          parent.children.splice(index, 1);
        } else {
          deletePOIs(parent, index)
        }
      } else if (parent.key === '15-1') {
        // console.log(parent.key,parent)
        if (parent.children[index].parameters.btKey === '') {
          parent.children.splice(index, 1);
        } else {
          deleteTimeSpace(parent, index)
        }
      } else if (parent.key === '16-1') {
        if (!parent.children[index].parameters.evalIndexSig) {
          parent.children.splice(index, 1);
          message.success('删除成功！')
        } else {
          deleteEvaluation(parent, index)
        }
      } else if (parent.key === '10-1') {
        if (!parent.children[index].parameters.scriptId) {
          parent.children.splice(index, 1);
        } else {
          deleteOoda(parent, index)
        }
      } else if (parent.key === '5-1') {
        if (parent.children[index].parameters.wpsKey === '') {
          parent.children.splice(index, 1);
        } else {
          deleteWaypoints(parent, index)
        }
      } else if (parent.key === '13-1') {
        // console.log(parent.key,parent)
        if (parent.children[index].parameters.btKey === '') {
          parent.children.splice(index, 1);
        } else {
          deleteProtocol(parent, index)
        }
      } else if (parent.key === '11-1') {
        if (parent.children[index].parameters.btKey === '') {
          parent.children.splice(index, 1);
        } else {
          deleteTree(parent, index)
        }

      } else if (parent.key === '12-1') {
        if (parent.children[index].parameters.doctSignature === '') {
          parent.children.splice(index, 1);
        } else {
          deleteDoc(parent, index)
        }

      } else if (parent.key === '8-1') {
        if (!parent.children[index].parameters.varSig) {
          parent.children.splice(index, 1);
          message.success('删除成功！')
        } else {
          deleteVariable({
            agentKey: route.query.agentKey,
            varKeyword: parent.children[index].parameters.varKeyword,
            varSig: parent.children[index].parameters.varSig
          }).then(res => {
            if (res.code === 200) {
              parent.children.splice(index, 1);
              message.success('删除成功！')
            }
          })
        }
      } else if (parent.key === '9-1') {
        if (!parent.children[index].parameters.scriptId) {
          parent.children.splice(index, 1);
          message.success('删除成功！')
        } else {
          deleteAction({
            agentKey: route.query.agentKey,
            scriptId: parent.children[index].parameters.scriptId,
          }).then(res => {
            if (res.code === 200) {
              parent.children.splice(index, 1);
              message.success('删除成功！')
            }
          })
        }
      } else if (parent.key.startsWith('1-1-')) {
        if (node.parameters.entityUUID) {
          let model = scene.getObjectByProperty('uuid', node.parameters.entityUUID);
          scene.remove(model);
        }
        parent.children.splice(index, 1);
        if (parent.parameters.childVolumeOffsets.length > 0) {
          parent.parameters.childVolumeOffsets.splice(index, 1);
        }
      } else if (parent.key === '4-1') {
        // 感知范围/感知范围集合：区分场景实体与装备实体，三维删除为可选
        try {
          const hasScene = typeof scene !== 'undefined' && scene && typeof scene.getObjectByProperty === 'function';
          if (hasScene) {
            const targetUUID = node.fieldModel || (node.agentData && node.agentData.uuid) || null;
            if (targetUUID && targetUUID !== scene.uuid) {
              const model = scene.getObjectByProperty('uuid', targetUUID);
              if (model && model !== scene) {
                scene.remove(model);
              }
            }
          }
        } catch (e) {
          console.warn('删除三维对象时出现问题，已忽略', e);
        }
        parent.children.splice(index, 1);
        message.success('删除成功！')

      } else {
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
  if (removedNodeKey) {
    selectedKeys.value = selectedKeys.value.filter(key => key !== removedNodeKey);
    if (selectedKeys.value.length === 0) {
      selectTreeNodeKey.value = '';
    }
  }
  if (isRemovingSelectedSubagent) {
    subagents = createDefaultSubagents();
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
    if (res.code === 200) {
      agentConfig = reactive(res.data)
      cognitiveConfig.value = agentConfig.cognitiveConfig
      if (agentConfig.agentJetdsCodes === null) {
        agentConfig.agentJetdsCodes = []
      }
      if(res.data.model) {
        if(res.data.model.sourceAgentKey) {
          agentConfig.isCustomModel = '0'
          agentConfig.agentModelKey = res.data.model.sourceAgentKey
        }else {
          agentConfig.isCustomModel = '1'
          agentConfig.agentModelKey = null
        }
      }
      if(res.data.model) {
        if(res.data.model.dimModelUrls) {
          AgentModelUrl.value = res.data.model?.dimModelUrls[0]?.url
          agentConfig.symbolName = res.data.model.mapIconUrl?.url
          agentConfig.thumbnail = res.data.model.thumbnail?.url
        }
      }else {
        let modelSlim = modelUrlList.value.filter(item => {
          return item.sig === res.data.modelUrlSlim;
        });
        if (modelSlim.length > 0 && modelSlim[0].modelUrl) {
          AgentModelUrl.value = modelSlim[0].modelUrl;
          if (modelSlim[0].mapIconUrl) {
            agentConfig.symbolName = modelSlim[0].mapIconUrl.url  //二维icon赋值
            agentConfig.thumbnail = modelSlim[0].thumbnail.url
          }
        }else{
          if(res.data.model?.dimModelUrls) {
          AgentModelUrl.value = res.data.model?.dimModelUrls[0]?.url
          agentConfig.symbolName = res.data.model.mapIconUrl?.url
          agentConfig.thumbnail = res.data.model.thumbnail?.url
        }
        }

      }
      if(res.data.model) {
        // 设置上传组件的初始数据
        uploadData.value = {
          thumbnailData: res.data.model.thumbnail || null,
          mapIconData: res.data.model.mapIconUrl || null,
          modelUrlData: res.data.model.dimModelUrls || null
        };
        
        if(res.data.model.dimModelUrls) {
          // 同时保存到 agentConfig 中（向后兼容）
        agentConfig.thumbnailData = res.data.model.thumbnail
        agentConfig.mapIconData = res.data.model.mapIconUrl
        agentConfig.modelUrlData = res.data.model.dimModelUrls[0]
        }
        
        console.log('agentEditPage: 设置初始上传数据', uploadData.value);
      }
      if (agentConfig.modelUrlSymbols) {
        if (agentConfig.modelUrlSymbols.length > 0) {
          // agentConfig.symbolName = agentConfig.modelUrlSymbols[0].symbolName
          // agentConfig.symbolSeries = agentConfig.modelUrlSymbols[0].symbolSeries
        }
      }
      if (route.query.type === 'Instagent') {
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
              title: element.axnNameI18n,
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
          if (e.varSchema === null) {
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
            if (saveSelectedName === i) {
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
          if (e.poiVarDefs === null) {
            e.poiVarDefs = []
          } else {
            for (const item of e.poiVarDefs) {
              if (item.varDecoratorSettings === null) {
                item.varDecoratorSettings = ''
              } else {
                item.varDecoratorSettings = JSON.stringify(item.varDecoratorSettings, null, 2)
              }
              if (item.varSchema === null) {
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
        const isInstagent = (route?.query?.type === 'Instagent') || (agentConfig?.agentType !== 'Scene');
        const hasScene = isInstagent && typeof scene !== 'undefined' && scene && typeof scene.add === 'function';
        for (let flI = 0; flI < res.data.fldmds.length; flI++) {
          const fldE = res.data.fldmds[flI];
          let fields = null;
          if (hasScene && typeof THREE !== 'undefined' && THREE && typeof THREE.Vector3 === 'function') {
            const fldePosition = new THREE.Vector3(fldE.offsetx, fldE.offsety, fldE.offsetz);
            //创建感知范围集合的方法
            fields = createField(fldePosition)
            // fields.add(agentCombination)
            fields.name = 'fields' + flI
            scene.add(fields)
            // intersects[0].object.userData.field = fields;
            // draggeControl.detach()
            // // 创建一个TransformControls并将整个感知范围集合组合传递给它
            // draggeControl.attach(fields);
          }
          if (targetChild) {
            targetChild.children.push({
              key: fldE.fldmdkey,
              title: fldE.fldmdName,
              fieldData: fldE,
              fieldModel: fields ? fields.uuid : null,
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
              if (fields && hasScene && typeof THREE !== 'undefined' && THREE && typeof THREE.Vector3 === 'function') {
                let agentCombination = createCircleCombination(new THREE.Vector3(0, 0, 0), 1, fldESmds.dpch, fldESmds.dazm, key)
                // selectedModel.key = generateUniqueId('radra')
                fields.add(agentCombination)
              }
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
          // let cartographicPositions = [];
          wayPointE.wps = wayPointE.wps.map((point) => {
            // let cartesianPoint = new Cesium.Cartesian3(point.wpsCore[0], point.wpsCore[1], point.wpsCore[2]);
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
    if (res.code === 200) {
      let modelSlim = modelUrlList.value.filter(item => {
        return res.data.modelUrlSlim === item.sig;
      });
      let modelUrl
      if(!modelSlim[0]) {
        modelUrl = res.data.model.dimModelUrls[0].url
      }else{
        modelUrl = modelSlim[0].modelUrl
      }
      e.childAgentUrl = modelUrl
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

 
 
 
//改变名称
const changTreeNodeName = (name) => {
  isNameExist({
    agentName: name,
    agentKey: route.query.agentKey
  }).then(res => {
    if(res.code === 200) {
      agentConfigArray[0].title = name
      isNameExistStatus.value = true
      // 触发表单校验
      nextTick(() => {
        formRef.value?.validateFields(['agentName']);
      });
    }else {
      message.error(res.message)
      isNameExistStatus.value = false
      // 触发表单校验
      nextTick(() => {
        formRef.value?.validateFields(['agentName']);
      });
    }
  })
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
const onContextMenuClick = async (treeKey) => {
  if (treeKey === '9-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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
          access: 1,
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
        agentAxnsConfig.axnNameI18n = name
        let pushData = {
          key: key,
          title: agentAxnsConfig.axnNameI18n,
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
  } else if (treeKey === '4-1') {
    // message.info('选择下方感知范围卡片进行拖动!')
    showAddPerception.value = true
  } else if (treeKey === '13-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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
  } else if (treeKey === '15-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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
  } else if (treeKey === '11-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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
  } else if (treeKey === '10-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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
  } else if (treeKey === '8-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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
  } else if (treeKey === '12-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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
  } else if (treeKey === '6-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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
  } else if (treeKey === '7-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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
  } else if (treeKey === '5-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
        let key = element.key + '-' +new Date().getTime();
        let name = '任务路径' +  randomString(4)
        if (wayPonintsDataConfig.modelEntity) {
          removeEntityById(wayPonintsDataConfig.modelEntity)
          wayPonintsDataConfig.modelEntity = null
        }
        
        // 检查动力学状态决定路径点配置
        const hasImmobilityDynamics = checkDynamicsForImmobility();
        const dynamicsExist = hasDynamics();
        
        // 自动生成路径点时，禁用表单和绘制按钮，防止用户修改自动生成的配置
        const shouldDisableControls = true;
        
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
            // 新增字段控制禁用状态
            isFormDisabled: shouldDisableControls,
          })
        }
        
        // 根据动力学状态自动添加路径点
        if (hasImmobilityDynamics || !dynamicsExist) {
          // 添加一个路径点（不动点）
          wayPonintsDataConfig.wps = [{
            longitude: initPosition.value[0],
            latitude: initPosition.value[1], 
            height: initPosition.value[2],
            pointReferenceHei: 0,
            wpsCore: [initPosition.value[0], initPosition.value[1], initPosition.value[2], 0, 0],
            number: 0,
            useExt: 0,
            speed: 0,
            roll: 0,
            pitch: 0,
            yaw: 0,
            yawEx: 0
          }];
        } else {
          // 添加两个路径点（一条路径）
          wayPonintsDataConfig.wps = [
            {
              longitude: initPosition.value[0],
              latitude: initPosition.value[1], 
              height: initPosition.value[2],
              pointReferenceHei: 0,
              wpsCore: [initPosition.value[0], initPosition.value[1], initPosition.value[2], 0, 0],
              number: 0,
              useExt: 0,
              speed: 0,
              roll: 0,
              pitch: 0,
              yaw: 0,
              yawEx: 0
            },
            {
              longitude: initPosition.value[0] + 0.001,
              latitude: initPosition.value[1] + 0.001, 
              height: initPosition.value[2],
              pointReferenceHei: 0,
              wpsCore: [initPosition.value[0] + 0.001, initPosition.value[1] + 0.001, initPosition.value[2], 0, 1],
              number: 1,
              useExt: 0,
              speed: 0,
              roll: 0,
              pitch: 0,
              yaw: 0,
              yawEx: 0
            }
          ];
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
  } else if (treeKey === '1-1') {
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
        let key = '1-1-' + element.children.length + 1
        let name = '子级实体' + randomString(4)
        const selectedSubagentKey = selectedKeys.value?.[0];
        const selectedItem = selectedSubagentKey ? findItem(selectedSubagentKey, agentConfigArray[0].children) : null;
        const canCopySelectedSubagent = !!selectedItem && selectedItem.key !== treeKey && selectedItem.parameters && Object.prototype.hasOwnProperty.call(selectedItem.parameters, 'agentChild');
        if (canCopySelectedSubagent) {
          findTreeCopyData(agentConfigArray[0].children, key, name, subagents)
        } else {
          subagents = createDefaultSubagents()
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
  } else if (treeKey === '3-1') {
    // 动力学
    showAddDynamics.value = true
  } else if (treeKey === '16-1') {
    //评估指标
    for (let index = 0; index < agentConfigArray[0].children.length; index++) {
      const element = agentConfigArray[0].children[index];
      if (element.key === treeKey) {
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

//检查动力学dynPluginName是否包含immobility
const checkDynamicsForImmobility = () => {
  const dynamicsTypes = [
    'missionableDynamics',
    'locatableDynamics', 
    'navigatableDynamics',
    'freelanceableDynamics'
  ];
  
  for (const dynamicsType of dynamicsTypes) {
    const dynamics = agentConfig[dynamicsType];
    if (dynamics && dynamics.length > 0) {
      for (const dynamic of dynamics) {
        if (dynamic.dynPluginName === 'iagnt_dynamics_immobility') {
          return true;
        }
      }
    }
  }
  return false;
};

//检查是否有任何动力学
const hasDynamics = () => {
  const dynamicsTypes = [
    'missionableDynamics',
    'locatableDynamics', 
    'navigatableDynamics',
    'freelanceableDynamics'
  ];
  
  for (const dynamicsType of dynamicsTypes) {
    const dynamics = agentConfig[dynamicsType];
    if (dynamics && dynamics.length > 0) {
      return true;
    }
  }
  return false;
};

//重置表单数据
function resetForm (data) {
  for (let key in data) {
    if (data.hasOwnProperty(key)) {
      if (key === 'wps') {
        data[key] = [];
        
      }
      if (Array.isArray(data[key])) {
        resetForm(data[key]);
      } else if (typeof data[key] === 'object') {
        resetForm(data[key]);
      } else {
        if (key === 'offsetKey') {
          data[key] = generateUniqueKey()
        } else if (key === 'agentParent') {
          data[key] = route.query.agentKey
        } else if (key === 'isShowClear') {
          data[key] = false
        } else if (key === 'detachable') {
          data[key] = true
        } else if (key === 'attachable') {
          data[key] = true
        } else if (key === 'byAssembled') {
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
    if (item.key === selectedKeys.value[0]) {
      let copyPOi = deepCopy(item.parameters)
      if (item.key !== '6-1' && item.parameters.wayPointsEntity) {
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
      if (item.key !== '6-1') {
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
        if (item.key === iterator) {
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
      if (item.key === selectedKeys.value[0]) {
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
  console.log('拖拽信息:', info);
  const dropKey = info.node.key;
  const dragKey = info.dragNode.key;
  const dropPos = info.node.pos.split('-');
  const dropPosition = info.dropPosition - Number(dropPos[dropPos.length - 1]);
  
  console.log('拖拽详情:', {
    dropKey,
    dragKey,
    dropPosition,
    dropToGap: info.dropToGap,
    nodePos: info.node.pos,
    dragNodePos: info.dragNode.pos
  });
  
  // 获取拖拽节点和目标节点的父节点信息
  const getDragNodeParent = (data, key) => {
    for (let item of data) {
      if (item.children) {
        for (let i = 0; i < item.children.length; i++) {
          if (item.children[i].key === key) {
            return { parent: item, index: i };
          }
        }
        const result = getDragNodeParent(item.children, key);
        if (result) return result;
      }
    }
    return null;
  };
  
  const getDropNodeParent = (data, key) => {
    for (let item of data) {
      if (item.children) {
        for (let i = 0; i < item.children.length; i++) {
          if (item.children[i].key === key) {
            return { parent: item, index: i };
          }
        }
        const result = getDropNodeParent(item.children, key);
        if (result) return result;
      }
    }
    return null;
  };

  const dragParentInfo = getDragNodeParent(agentConfigArray, dragKey);
  const dropParentInfo = getDropNodeParent(agentConfigArray, dropKey);
  
  // 检查拖拽限制：只允许动作、参数、OODA的子节点在同层级下拖拽
  const isValidDrag = () => {
    // 检查路由状态，如果是detail模式则禁止拖拽
    if (route.query.status === 'detail') {
      message.warning('预览模式下不允许拖拽操作！');
      return false;
    }
    
    if (!dragParentInfo) return false;
    
    const dragParentKey = dragParentInfo.parent.key;
    
    // 只允许在这三个节点的子节点之间拖拽
    const allowedParentKeys = ['9-1', '8-1', '10-1']; // 动作、参数、OODA
    
    if (!allowedParentKeys.includes(dragParentKey)) {
      return false;
    }
    
    // 如果是拖拽到间隙（dropToGap: true），检查是否在同一层级
    if (info.dropToGap) {
      if (!dropParentInfo) return false;
      const dropParentKey = dropParentInfo.parent.key;
      
      // 必须是同一层级（同一个父节点）
      if (dragParentKey !== dropParentKey) {
        message.warning('只能在同一类型的节点之间拖拽改变顺序！');
        return false;
      }
    } else {
      // 如果是拖拽到节点内容上（dropToGap: false），检查是否拖拽到对应的父节点
      const dropKey = info.node.key;
      
      // 允许拖拽到对应的父节点（插入到第一个位置）
      if (dropKey === dragParentKey) {
        return true;
      }
      
      // 不允许拖拽到其他同级子节点内部
      if (allowedParentKeys.includes(dropKey)) {
        if (dropKey !== dragParentKey) {
          message.warning('只能在同一类型的节点之间拖拽改变顺序！');
          return false;
        }
      } else {
        message.warning('只能改变节点顺序，不能拖拽到其他节点内部！');
        return false;
      }
    }
    
    return true;
  };
  
  if (!isValidDrag()) {
    return; // 阻止无效的拖拽操作
  }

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
    // 拖拽到父节点内容上，插入到第一个位置
    loop(data, dropKey, item => {
      item.children = item.children || [];
      item.children.unshift(dragObj); // 插入到第一个位置
    });
  } else {
    // 拖拽到间隙，根据dropPosition决定插入位置
    let ar = [];
    let i = 0;
    loop(data, dropKey, (_item, index, arr) => {
      ar = arr;
      i = index;
    });
    
    if (dropPosition === -1) {
      // 拖拽到目标节点之前
      ar.splice(i, 0, dragObj);
    } else if (dropPosition === 1) {
      // 拖拽到目标节点之后
      ar.splice(i + 1, 0, dragObj);
    } else {
      // 其他情况的默认处理
      ar.splice(i + 1, 0, dragObj);
    }
  }
  
  agentConfigArray = data;
  
  
// 调用相应的接口更新顺序
const updateOrder = async () => {
  const parentKey = dragParentInfo.parent.key;
  
  // 从agentConfigArray总数据中获取完整的三个数组
  let axns = [];
  let vardefs = [];
  let oodas = [];
  
  // 查找动作数组 (key: '9-1')
  loop(data, '9-1', (item) => {
    if (item.children) {
      axns = item.children.map(child => {
        const axnData = { ...child.parameters };
        // 确保 varSchema 和 varDecoratorSettings 是对象而不是字符串
        if (axnData.vardefs) {
          axnData.vardefs = axnData.vardefs.map(vardef => ({
            ...vardef,
            varSchema: typeof vardef.varSchema === 'string' ? JSON.parse(vardef.varSchema || '{}') : vardef.varSchema,
            varDecoratorSettings: typeof vardef.varDecoratorSettings === 'string' ? JSON.parse(vardef.varDecoratorSettings || '{}') : vardef.varDecoratorSettings
          }));
        }
        return axnData;
      });
    }
  });
  
  // 查找参数数组 (key: '8-1') - 这里应该是顶级的 vardefs，不是动作内的
  loop(data, '8-1', (item) => {
    if (item.children) {
      vardefs = item.children.map(child => {
        const vardefData = { ...child.parameters };
        // 确保 varSchema 和 varDecoratorSettings 是对象
        return {
          ...vardefData,
          varSchema: typeof vardefData.varSchema === 'string' ? JSON.parse(vardefData.varSchema || '{}') : vardefData.varSchema,
          varDecoratorSettings: typeof vardefData.varDecoratorSettings === 'string' ? JSON.parse(vardefData.varDecoratorSettings || '{}') : vardefData.varDecoratorSettings
        };
      });
    }
  });
  
  // 查找OODA数组 (key: '10-1')
  loop(data, '10-1', (item) => {
    if (item.children) {
      oodas = item.children.map(child => {
        const oodaData = { ...child.parameters };
        // 确保 scriptTalk 是数组
        if (oodaData.scriptTalk && !Array.isArray(oodaData.scriptTalk)) {
          oodaData.scriptTalk = [];
        }
        return oodaData;
      });
    }
  });
  
  // 根据父节点类型调用不同的接口，但都传递完整的三个数组
  const apiData = {
    agentKey: route.query.agentKey,
    axns: axns,
    vardefs: vardefs,
    oodas: oodas
  };
  
  if (parentKey === '9-1') {
    // 动作顺序更新
    try {
      await setActionOrder(apiData);
      message.success('动作顺序更新成功');
    } catch (error) {
      message.error('更新动作顺序失败');
      console.error('Update action order error:', error);
    }
  } else if (parentKey === '8-1') {
    // 参数顺序更新
    try {
      await setVariableOrder(apiData);
      message.success('参数顺序更新成功');
    } catch (error) {
      message.error('更新参数顺序失败');
      console.error('Update variable order error:', error);
    }
  } else if (parentKey === '10-1') {
    // OODA顺序更新
    try {
      await setOODAOrder(apiData);
      message.success('OODA顺序更新成功');
    } catch (error) {
      message.error('更新OODA顺序失败');
      console.error('Update OODA order error:', error);
    }
  }
};
  
  // 执行顺序更新
  updateOrder();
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

let saveSelectedName
//点击保存Agent数据
const saveComData = (value) => {
  const normalizeVarDefaultNumber = (item) => {
    if (!item) return
    if ((item.varType === 'Number' || item.varType === 'Integer') && Array.isArray(item.varDefault)) {
      item.varDefault = item.varDefault.map(v => {
        if (typeof v === 'number') return v
        if (v === '' || v === null || v === undefined) return v
        const n = Number(v)
        if (Number.isNaN(n)) return v
        return n
      })
    }
  }
  if (!agentConfig) {
    message.error('请先填写Agent的相关的配置！')
    return
  } else {
    if (agentConfig.agentKeyword === '' || agentConfig.agentNameI18n === '' || agentConfig.agentName === '') {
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
    if (iterator.key === '9-1') {
      for (const item of iterator.children) {
        if (item.parameters.scriptId === '') {
          delete item.parameters.scriptId
        }
        if (item.parameters.varSchema === '') {
          item.parameters.varSchema = {}
        } //vardefs
        if (item.parameters.vardefs) {
          item.parameters.vardefs.map(e => {
            if (typeof e.varDecoratorSettings === 'string') {
              if (e.varDecoratorSettings) {
                e.varDecoratorSettings = JSON.parse(e.varDecoratorSettings)
              }
            }
            normalizeVarDefaultNumber(e)
          })
        }
        if (item.parameters.axnScriptList) {
          item.parameters.axnScript = item.parameters.axnScriptList.split("\n")
        }
        console.log(item.parameters)
        agentCopy.axns.push({ ...item.parameters })
      }
    } else if (iterator.key === '11-1') {//行为树保存数据
      // if (treeConfig.value.btKey) { agentCopy.bts.push({ ...treeConfig.value }) }
      for (const item of iterator.children) {
        agentCopy.bts.push({ ...item.parameters })
      }
    } else if (iterator.key === '8-1') {
      for (const item of iterator.children) {
        if (!item.parameters.varDecoratorSettings) {
          item.parameters.varDecoratorSettings = {}; // 如果不存在，创建一个空对象
        } else if (typeof item.parameters.varDecoratorSettings === 'string') {
          item.parameters.varDecoratorSettings = JSON.parse(item.parameters.varDecoratorSettings); // 如果是字符串，解析为对象
        }
        if (item.parameters.varSchema === '') {
          item.parameters.varSchema = {}
        } else {
          if (typeof item.parameters.varSchema === 'string') {
            item.parameters.varSchema = JSON.parse(item.parameters.varSchema)
          }
        }
        normalizeVarDefaultNumber(item.parameters)
        agentCopy.vardefs.push({ ...item.parameters })
      }
    } else if (iterator.key === '5-1') {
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
        if (item.parameters.wps.length === 0) {
          message.error('请选择任务路径位置！')
          return
        }
        if (item.parameters.wpsKey === '') {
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
    } else if (iterator.key === '1-1') {
      for (const item of iterator.children) {
        let offsetList = []
        if (item.parameters.asmKey === '') {
          delete item.parameters.asmKey
        }
        for (const itChildren of item.children) {
          if (itChildren) {
            delete itChildren.parameters.entityUUID
            offsetList.push({ ...itChildren.parameters })
          }
        }
        item.parameters.childVolumeOffsets = offsetList
        if (item.parameters.agentChild === null || item.parameters.agentParent === null) {
          message.error('组装关系子级不可为空！');
          return; // Stop further execution if validation fails
        }

        if (item.parameters.childVolume <= 0) {
          message.error('子项实例数量必须大于0！');
          return; // Stop further execution if validation fails
        }
        agentCopy.subagents.push({ ...item.parameters })
      }
    } else if (iterator.key === '6-1') {
      for (let poiI = 0; poiI < iterator.children.length; poiI++) {
        const item = iterator.children[poiI];
        // }
        // for (const item of iterator.children) {
        //如果
        if (selectedKeys.value[0] === item.key) {
          saveSelectedName = poiI
        }
        // console.log(item,'poi')
        // console.log(item.parameters,'poi.parameters')
        if (item.parameters.poiPoint.length === 0 && !item.parameters.poiGeoJSON.features) {
          message.error('请设置poi兴趣点的位置！')
          return
        }
        if (item.parameters.poiName === '') {
          message.error('请填写poi名称！')
          return
        }
        item.parameters.poiKeyword = item.parameters.poiName
        item.parameters.poiNameI18n = item.parameters.poiName
        delete item.parameters.wayPointsEntityId
        for (const poiV of item.parameters.poiVarDefs) {
          if (poiV.varSchema === '') {
            poiV.varSchema = {}
          } else {
            poiV.varSchema = JSON.parse(poiV.varSchema)
          }
          if (!poiV.varDecoratorSettings) {
            poiV.varDecoratorSettings = {}
          } else {
            poiV.varDecoratorSettings = JSON.parse(poiV.varDecoratorSettings)
          }
          normalizeVarDefaultNumber(poiV)
        }
        if (item.parameters.poiKey === '') {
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
    } else if (iterator.key === '13-1') {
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
      if (addAgentKey && fldItem.fieldData.fldmdkey !== '') {
        fldmds[fldmds.length - 1].fldmdkey = fldItem.fieldData.fldmdkey
      }
      if (fldItem.children.length > 0) {
        for (const f of fldItem.children) {
          if (!addAgentKey || f.data.fldid === '' || f.data.modsig === '') {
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
      if (iterator.key === '10-1') {
        for (const item of iterator.children) {
          if (item.parameters.scriptId === '') {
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
        }
        targetArray.push({ ...item.dynamics });
      }
    };
    //循环树节点中的动力学数据
    for (const iterator of agentConfigArray[0].children) {
      if (iterator.key === '3-1') {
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
  if (agentCopy.stopCond.vicinityDist === null) {
    agentCopy.stopCond.vicinityDist = 0
  }
  if(agentCopy.isCustomModel === '1') {
    agentCopy.modelUrl = agentCopy.modelUrlData?.url
    agentCopy.mapIcon = agentCopy.mapIconData?.url
    agentCopy.thumbnail = agentCopy.thumbnailData?.url
    agentCopy.model.sourceAgentKey = ''
    agentCopy.model.modelName = agentCopy.agentName
    agentCopy.model.introduction = agentCopy.agentDesc || ''
    //判断dimModelUrls是否为数组
    if(!Array.isArray(agentCopy.model.dimModelUrls)) {
      agentCopy.model.dimModelUrls = [{
        url: agentCopy.dimModelUrls?.url || agentCopy.model.dimModelUrls?.url,
        selected: true,
        mutexType: agentCopy.dimModelUrls?.mutexType || agentCopy.model.dimModelUrls?.mutexType,
        fileSize: agentCopy.dimModelUrls?.fileSize || agentCopy.model.dimModelUrls?.fileSize,
        bucket: agentCopy.dimModelUrls?.bucket || agentCopy.model.dimModelUrls?.bucket,
        ossSig: agentCopy.dimModelUrls?.ossSig || agentCopy.model.dimModelUrls?.ossSig,
      }]
    }
  }
  editAgentsData(agentCopy).then(res => {
    if (res.code === 200) {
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
      if(agentCopy.isCustomModel === '0') {
        // 如果选择的是已有仿真模型
        copyAgentModel({
          agentKey: agentCopy.agentKey,
          agentModelKey: agentCopy.agentModelKey
        }).then(copyRes=>{
          if(copyRes.code !== 200) {
            message.error(copyRes.message)
          }
        })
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
        message.error(res.message)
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

  if (isOffset === 1) {
    return
  }
  if (selectedKey.length === 0) {
    isOODAofAxns.value = 0
    isAddAgent.value = false
    return
  }
  if (selectedKey[0] === agentConfigArray[0].key) {
    agentConfig = reactive(e.node.formDataNode)
    isOODAofAxns.value = 3
    return
  } else {
    isOODAofAxns.value = 0
  }

  if (e.node.parent) {
    //动作
    if (e.node.parent.key === '9-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 2
      agentAxnsConfig = e.node.parameters
      setTimeout(() => {
        isOODAofAxns.value = 1
      }, 10);
      return
    } else if (e.node.parent.key === '15-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 17
      tsmarksConfig.value = e.node.parameters
    } else if (e.node.parent.key === '16-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 19
      evalIndexesConfig.value = e.node.parameters
    } else if (e.node.parent.key === '13-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 15
      e.node.parameters.comStackLayers.map(item => {
        item.pluginSettingsData = JSON.stringify(item.pluginObjectSetting);
        return item;
      });
      commStackConfig.value = e.node.parameters
      return
    } else if (e.node.parent.key === '11-1') {
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 13
      treeConfig.value = e.node.parameters
      return
    } else if (e.node.parent.key === '10-1') {
      //ooda
      selectAxnsKey.value = selectedKeys.value[0]
      // isOODAofAxns.value = 2
      oodaConfig = e.node.parameters
      oodaConfig.oodaScriptList = e.node.parameters.oodaScriptList

      setTimeout(() => {
        isOODAofAxns.value = 2
      }, 10);
      return
    } else if (e.node.parent.key === '12-1') {
      //条令
      selectAxnsKey.value = selectedKeys.value[0]
      isOODAofAxns.value = 14
      doctrineFormData.value = e.node.parameters
      return
    } else if (e.node.parent.key === '8-1') {
      //设置参数
      selectAxnsKey.value = selectedKey[0]
      isOODAofAxns.value = 7
      vardefsConfig.value = e.node.parameters
      return
    } else if (e.node.parent.key === '6-1') {
      //POIs
      selectAxnsKey.value = selectedKey[0]
      isOODAofAxns.value = 8
      pois.value = e.node.parameters
      handleSelectPoiNode(pois.value)
      return
    } else if (e.node.parent.key === '5-1') {
      //任务路径
      selectAxnsKey.value = selectedKeys.value[0]
      if (wayPonintsDataConfig.modelEntity) {
        removeEntityById(wayPonintsDataConfig.modelEntity)
        wayPonintsDataConfig.modelEntity = null
      }
      isOODAofAxns.value = 6
      wayPonintsDataConfig = e.node.parameters
      
      // 对于已存在的任务路径，根据是否已有路径点判断是否禁用
      // 如果已有路径点，说明是自动生成的，应该禁用
      const shouldDisableControls = wayPonintsDataConfig.wps && wayPonintsDataConfig.wps.length > 0;
      wayPonintsDataConfig.isFormDisabled = shouldDisableControls;

      setTimeout(() => {
        handleSelectWaypointsNode(wayPonintsDataConfig)
      }, 100);
      return
    } else if (e.node.parent.key === '1-1') {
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
  if (selectedKey[0] === '3-1') {
    isOODAofAxns.value = 9
    return
  }
  if (selectedKey[0] === '14-1') {
    isOODAofAxns.value = 16
    return
  }
  if (selectedKey[0] === '4-1') {
    isAddAgent.value = true
    return
  }
  if (e.node.parent?.key === '4-1') {
    let mesh
    // 先赋值配置，后续根据是否存在 THREE 对象决定是否绑定操作轴
    fldmdsConfig.value = reactive(e.selectedNodes[0].fieldData)

    // 若节点包含 fieldModel，尝试在 three.js 场景中定位对应对象
    if (e.selectedNodes[0].fieldModel) {
      scene.traverse((object) => {
        if (object.uuid === e.selectedNodes[0].fieldModel) {
          mesh = object;
        }
      });
    }

    if (draggeControl && mesh) {
      // 场景实体：找到 THREE 对象，绑定操作轴并赋值 uuid
      draggeControl.detach()
      await draggeControl.attach(mesh);
      draggeControl.addEventListener('change', function () {
        onTransformChange(mesh, 2);
      });
      fldmdsConfig.value.fieldModel = mesh.uuid
    } else {
      // 地图装备实体或未找到 THREE 对象：避免空引用并保持配置编辑可用
      if (!fldmdsConfig.value.fieldModel) {
        // 使用 scene.uuid 作为占位，防止后续逻辑读取 undefined 导致异常
        // 地图交互不依赖 THREE 实体，后续仅进行参数编辑
        // fldmdsConfig.value.fieldModel = scene.uuid
      }
    }

    isAddAgent.value = true
    isOODAofAxns.value = 4
    return
  }

  if (e.node.parent?.parent) {
    if (e.node.parent.parent.key === '4-1') {
      // domainConfig = reactive({})
      // isOODAofAxns.value = 0
      domainConfig.value = e.selectedNodes[0].data
      isAddAgent.value = true
      isOODAofAxns.value = 5
      return
    } else if (e.node.parent.parent.key === '1-1') {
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
    if (currentPoint.name === 'pointVertical1') {
      for (let index = 0; index < currentPoint.parent.children.length; index++) {
        const element = currentPoint.parent.children[index];
        if (element.name === 'pointVertical2') {
          return element
        }
      }
    } else {
      for (let index = 0; index < currentPoint.parent.children.length; index++) {
        const element = currentPoint.parent.children[index];
        if (element.name === 'pointVertical1') {
          return element
        }
      }
    }
  } else {
    if (currentPoint.name === 'pointHorizontal1') {
      for (let index = 0; index < currentPoint.parent.children.length; index++) {
        const element = currentPoint.parent.children[index];
        if (element.name === 'pointHorizontal2') {
          return element
        }
      }
    } else {
      for (let index = 0; index < currentPoint.parent.children.length; index++) {
        const element = currentPoint.parent.children[index];
        if (element.name === 'pointHorizontal1') {
          return element
        }
      }
    }
  }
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
        if (element.name === 'horizontalCircleGroup') { // 仅选择圆点进行拖拽控制
          for (const e of element.children) {
            if (e.name.includes('point')) { // 仅选择圆点进行拖拽控制
              const circleCenter = new THREE.Vector3(0, 0, 0); // 圆心的坐标，根据你的场景设置
              const circlePoints = getHorizontalCircleEdgePoints(circleCenter, 1, 500)
              pointArray.push({ object: e, circlePoints });
            }
          }
        } else {
          if (element.name === 'verticalCircleGroup') {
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
      dragControls.addEventListener('dragstart', function () {
        controls.enabled = false; //禁止相机等移动
      });
      //拖拽中
      dragControls.addEventListener('drag', function (event) {
        const newPosition = event.object.position.clone();
        const circlePoints = pointArray.find(item => item.object === event.object).circlePoints;
        const isVerticalCircle = event.object.name.includes('pointVertical'); // 判断是否是垂直圆
        // 如果是垂直圆并且x小于0，将x坐标限制为0
        if (isVerticalCircle) {
          // 限制 x 最小为 0
          newPosition.x = Math.max(0, newPosition.x);
          // 如果限制了 x,也要限制 z
          if (newPosition.x === 0) {
            newPosition.z = event.object.position.z;
          }
        } else {
          //判断方位角的圆形最大拖动角度为180
          if (event.object.name === 'pointHorizontal1') {
            for (let index = 0; index < event.object.parent.children.length; index++) {
              const element = event.object.parent.children[index];
              if (element.name === 'pointHorizontal2') {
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
              if (element.name === 'pointHorizontal1') {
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
          if (event.object.name === 'pointHorizontal2' || event.object.name === 'pointVertical2') {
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
          if (iterator.fieldModel === event.object.parent.parent.parent.uuid) {
            fldmdsConfig.value = iterator.fieldData
            treeNodeData = iterator
          }
        }
        if (currentPointId) {
          if (event.object.name === 'pointHorizontal1') {
            for (let index = 0; index < event.object.parent.children.length; index++) {
              const element = event.object.parent.children[index];
              if (element.name === 'pointHorizontal2') {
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
              if (element.name === 'pointHorizontal1') {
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
          if (event.object.name === 'pointVertical1') {
            for (let index = 0; index < event.object.parent.children.length; index++) {
              const element = event.object.parent.children[index];
              if (element.name === 'pointVertical2') {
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
              if (element.name === 'pointVertical1') {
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
                if (o.name === "sectorHorGroup") {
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
        // const horizontalCircleGroupLength = boundingBox.max.x - boundingBox.min.x;
        let verticalGeo
        event.object.parent.parent.traverse((object) => {
          if (object.name === "verticalCircleGroup") {
            object.traverse((obj) => {
              obj.traverse((o) => {
                if (o.name === "verGroupSector") {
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
dracoLoader.setDecoderPath(window.isOutLine ? '/draco/' : 'https://www.gstatic.com/draco/versioned/decoders/1.5.6/');
dracoLoader.setDecoderConfig({ type: 'wasm' });

const initCanvasModal = async () => {
  try {
    loadingThree.value = true;
    // 创建场景
    scene = new THREE.Scene();
    scene.background = new THREE.Color(0xffffff);
    
    if (canvas.value) {
      // 创建相机
      const parent = canvas.value.parentElement;
      const width = parent.clientWidth;
      const height = parent.clientHeight;
      camera = new THREE.PerspectiveCamera(60, width / height, 0.1, 1000);
      
      // 创建抗锯齿渲染器
      renderer = new THREE.WebGLRenderer({ 
        canvas: canvas.value, 
        antialias: true,
        preserveDrawingBuffer: true // 允许截图
      });
      renderer.setSize(width, height);
      renderer.setClearColor(0xffffff, 1);

      // 检查WebGL支持
      if (!renderer.getContext()) {
        throw new Error('浏览器不支持WebGL');
      }

      // 设置变换控制器
      draggeControl = new TransformControls(camera, renderer.domElement);
      draggeControl.space = 'world';
      draggeControl.setSize(0.5);
      
      // 拖拽时禁用相机控制
      draggeControl.addEventListener('dragging-changed', (event) => {
        if (controls) controls.enabled = !event.value;
      });

      // 获取模型URL和扩展名
      const filePath = AgentModelUrl.value;
      const fileExtension = getModelFileExtension(filePath);
      
      try {
        console.log('正在通过fetch加载模型:', filePath);
        
        // 1. 使用fetch获取模型文件（处理CORS）
        const response = await fetch(filePath, {
          mode: 'cors',
          cache: 'no-cache',
          credentials: 'omit'
        });
        
        if (!response.ok) {
          throw new Error(`请求失败: ${response.status}`);
        }

        // 2. 转换为Blob对象
        const blob = await response.blob();
        const objectUrl = URL.createObjectURL(blob);

        // 3. 根据文件类型选择加载器
        let loader;
        let modelData;
        
        switch(fileExtension) {
          case 'obj':
            loader = new OBJLoader();
            modelData = await new Promise((resolve, reject) => {
              loader.load(objectUrl, resolve, undefined, reject);
            });
            model = modelData;
            break;
            
          case 'glb':
          case 'gltf':
            loader = new GLTFLoader();
            loader.setDRACOLoader(dracoLoader);
            modelData = await new Promise((resolve, reject) => {
              loader.load(objectUrl, resolve, undefined, reject);
            });
            model = modelData.scene;
            // 处理动画
            if (modelData.animations?.length > 0) {
              mixer = new THREE.AnimationMixer(model);
              modelData.animations.forEach(anim => {
                mixer.clipAction(anim).play();
              });
            }
            break;
            
          case 'fbx':
            loader = new FBXLoader();
            modelData = await new Promise((resolve, reject) => {
              loader.load(objectUrl, resolve, undefined, reject);
            });
            model = modelData;
            break;
            
          default:
            throw new Error('不支持的模型格式');
        }

        // 4. 释放Blob内存
        URL.revokeObjectURL(objectUrl);
        
        // 处理加载完成的模型
        processLoadedModel(model);
        
      } catch (error) {
        console.error('模型加载失败:', error);
        loadingThree.value = false;
        return;
      }

      loadingThree.value = false;
    }
  } catch (error) {
    console.error('初始化失败:', error);
    loadingThree.value = false;
  }
};

// 处理加载完成的模型
function processLoadedModel (model) {
  // 设置模型初始状态
  model.scale.set(1, 1, 1);
  model.rotation.set(Math.PI, -Math.PI, 0);
  
  // 设置材质半透明
  model.traverse((node) => {
    if (node.isMesh) {
      node.material.transparent = true;
      node.material.opacity = 0.7;
      // 确保材质可以投射阴影
      node.castShadow = true;
      node.receiveShadow = true;
    }
  });

  // 计算模型尺寸
  const bbox = new THREE.Box3().setFromObject(model);
  const size = new THREE.Vector3();
  bbox.getSize(size);
  const maxDim = Math.max(size.x, size.y, size.z);
  
  // 添加到场景
  scene.add(model);
  if (draggeControl._root) {
    scene.add(draggeControl._root);
    draggeControl.attach(model);
  }

  // 添加坐标轴辅助
  const axesHelper = new THREE.AxesHelper(maxDim);
  scene.add(axesHelper);

  // 创建坐标轴标签
  const createAxisLabel = (text, color, position) => {
    const canvas = document.createElement('canvas');
    canvas.width = 256;
    canvas.height = 256;
    const ctx = canvas.getContext('2d');
    ctx.font = 'Bold 200px Arial';
    ctx.fillStyle = `#${color.toString(16).padStart(6, '0')}`;
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText(text, 128, 128);
    
    const texture = new THREE.CanvasTexture(canvas);
    const material = new THREE.SpriteMaterial({ 
      map: texture,
      transparent: true
    });
    
    const sprite = new THREE.Sprite(material);
    sprite.scale.set(0.5, 0.25, 1);
    sprite.position.copy(position.multiplyScalar(0.8));
    scene.add(sprite);
  };

  createAxisLabel('X', 0xff0000, new THREE.Vector3(maxDim, 0, 0));
  createAxisLabel('Y', 0x00ff00, new THREE.Vector3(0, maxDim, 0));
  createAxisLabel('Z', 0x0000ff, new THREE.Vector3(0, 0, maxDim));

  // 设置相机位置
  const cameraDistance = calculateCameraDistance(size);
  camera.position.set(0, 0, cameraDistance);
  camera.far = 100000;
  camera.updateProjectionMatrix();

  // 设置灯光系统
  setupLights();
  
  // 添加地面网格
  const gridSize = maxDim + 10;
  const gridDivisions = 100;
  const gridHelper = new THREE.GridHelper(gridSize, gridDivisions);
  gridHelper.rotation.x = Math.PI / 2;
  scene.add(gridHelper);

  // 初始化轨道控制器
  controls = new OrbitControls(camera, renderer.domElement);
  controls.minDistance = 1.6;
  controls.maxDistance = cameraDistance * 3;
  controls.enableDamping = true;
  controls.dampingFactor = 0.05;

  // 开始渲染循环
  animate();
}

// 设置灯光
function setupLights () {
  // 主定向光
  const mainLight = new THREE.DirectionalLight(0xffffff, 2);
  mainLight.position.set(0, 10, 10);
  mainLight.castShadow = true;
  mainLight.shadow.mapSize.width = 2048;
  mainLight.shadow.mapSize.height = 2048;
  
  // 辅助光
  const fillLight1 = new THREE.DirectionalLight(0xffffff, 0.5);
  fillLight1.position.set(-10, 5, 5);
  
  const fillLight2 = new THREE.DirectionalLight(0xffffff, 0.5);
  fillLight2.position.set(10, 5, 5);
  
  // 点光源
  const pointLight = new THREE.PointLight(0xffffff, 1, 20);
  pointLight.position.set(0, 0, 10);
  
  // 环境光
  const ambientLight = new THREE.AmbientLight(0xffffff, 0.5);
  
  scene.add(mainLight, fillLight1, fillLight2, pointLight, ambientLight);
}

// 动画循环
function animate () {
  // 检查renderer是否存在，如果不存在则停止动画循环
  if (!renderer || !scene || !camera) {
    return;
  }
  
  animationId = requestAnimationFrame(animate);
  
  if (mixer) mixer.update(0.016); // 更新动画
  
  if (controls) controls.update(); // 更新控制器
  
  renderer.render(scene, camera); // 渲染场景
}

//拖拽事件
const startDrag = (index, event) => {
  event.dataTransfer.setData('text', index.toString());
  event.dataTransfer.dropEffect = 'copy';
  selectedModel = deepCopy(sonModelList.value[index])
  selectedModel.data.agentKey = generateUniqueId('radar')
};
const loadModel = async (modelLink) => {
  loadingThree.value = true;
  
  // 检查是否是外部URL
  const isExternalUrl = modelLink?.startsWith('http://') || modelLink?.startsWith('https://');
  
  if (isExternalUrl) {
    console.log('检测到外部URL，使用特殊处理:', modelLink);
    try {
      // 对外部URL使用特殊的加载方法
      const result = await loadExternalModel(modelLink);
      loadingThree.value = false;
      return result;
    } catch (error) {
      loadingThree.value = false;
      console.error('外部URL加载失败:', error);
      throw error;
    }
  }
  
  // 原有的本地文件加载逻辑
  return new Promise((resolve, reject) => {
    const fileExtension = getModelFileExtension(modelLink);
    let modelLoader = null;

    switch (fileExtension) {
      case 'obj':
        modelLoader = new OBJLoader();
        break;
      case 'glb':
      case 'gltf':
        modelLoader = new GLTFLoader();
        break;
      case 'fbx':
        modelLoader = new FBXLoader();
        break;
      default:
        // 部分资源链接没有扩展名，默认按 GLTF 尝试加载
        console.warn('Unknown file extension, fallback to GLTFLoader', { modelLink, fileExtension });
        modelLoader = new GLTFLoader();
        break;
    }
    
    modelLoader.load(
      modelLink, 
      (gltf) => {
        loadingThree.value = false;
        resolve(gltf);
      }, 
      (progress) => {
        if (progress.total > 0) {
          console.log(`Loading model: ${(progress.loaded / progress.total * 100).toFixed(2)}%`);
        }
      }, 
      (error) => {
        loadingThree.value = false;
        console.error('模型加载错误:', error);
        reject(error);
      }
    );
  });
};

// 专门处理外部URL的模型加载函数
const loadExternalModel = async (modelUrl) => {
  console.log('开始加载外部模型:', modelUrl);
  
  try {
    // 方法1: 直接使用GLTFLoader加载
    const loader = new GLTFLoader();
    const dracoLoader = new DRACOLoader();
    dracoLoader.setDecoderPath(window.isOutLine ? '/draco/' : 'https://www.gstatic.com/draco/versioned/decoders/1.5.6/');
    dracoLoader.setDecoderConfig({ type: 'wasm' });
    loader.setDRACOLoader(dracoLoader);
    
    return new Promise((resolve, reject) => {
      loader.load(
        modelUrl,
        (gltf) => {
          console.log('外部模型加载成功');
          resolve(gltf);
        },
        (progress) => {
          if (progress.total > 0) {
            console.log('加载进度:', (progress.loaded / progress.total * 100).toFixed(2) + '%');
          }
        },
        (error) => {
          console.error('外部模型加载失败，尝试备用方法:', error);
          // 备用方法: 通过fetch下载后使用blob URL
          loadModelViaFetch(modelUrl).then(resolve).catch(reject);
        }
      );
    });
  } catch (error) {
    console.error('加载外部模型时出错:', error);
    throw error;
  }
};

// 通过fetch下载模型的备用方法
const loadModelViaFetch = async (modelUrl) => {
  try {
    console.log('尝试通过fetch下载模型:', modelUrl);
    
    const response = await fetch(modelUrl, {
      mode: 'cors',
      credentials: 'omit'
    });
    
    if (!response.ok) {
      throw new Error(`HTTP ${response.status}: ${response.statusText}`);
    }
    
    const blob = await response.blob();
    const blobUrl = URL.createObjectURL(blob);
    
    const loader = new GLTFLoader();
    const dracoLoader = new DRACOLoader();
    dracoLoader.setDecoderPath(window.isOutLine ? '/draco/' : 'https://www.gstatic.com/draco/versioned/decoders/1.5.6/');
    dracoLoader.setDecoderConfig({ type: 'wasm' });
    loader.setDRACOLoader(dracoLoader);
    
    return new Promise((resolve, reject) => {
      loader.load(
        blobUrl,
        (gltf) => {
          URL.revokeObjectURL(blobUrl);
          console.log('通过fetch方法加载模型成功');
          resolve(gltf);
        },
        undefined,
        (error) => {
          URL.revokeObjectURL(blobUrl);
          reject(error);
        }
      );
    });
  } catch (error) {
    console.error('Fetch方法加载模型失败:', error);
    throw error;
  }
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

const resolveModelUrlBySig = (modelIdentifier) => {
  if (!modelIdentifier) return '';
  const modelSlim = modelUrlList.value.find(item => item.sig === modelIdentifier);
  return modelSlim?.modelUrl || modelIdentifier;
};

const getModelFileExtension = (modelLink) => {
  if (!modelLink || typeof modelLink !== 'string') return '';

  const getExtensionFromPath = (path) => {
    if (!path || typeof path !== 'string') return '';
    const sanitizedPath = path.split('#')[0].split('?')[0];
    const fileName = sanitizedPath.split('/').pop() || '';
    const dotIndex = fileName.lastIndexOf('.');
    if (dotIndex <= 0 || dotIndex >= fileName.length - 1) return '';
    return fileName.slice(dotIndex + 1).trim().toLowerCase();
  };

  const directExt = getExtensionFromPath(modelLink);
  if (directExt) return directExt;

  try {
    const parsedUrl = new URL(modelLink, window.location.origin);
    const pathnameExt = getExtensionFromPath(parsedUrl.pathname);
    if (pathnameExt) return pathnameExt;

    const queryKeys = ['file', 'filename', 'fileName', 'name', 'key', 'path', 'url', 'object'];
    for (const key of queryKeys) {
      const queryValue = parsedUrl.searchParams.get(key);
      if (!queryValue) continue;
      const queryExt = getExtensionFromPath(decodeURIComponent(queryValue));
      if (queryExt) return queryExt;
    }
  } catch (_error) {
    // 忽略 URL 解析异常，保留空扩展名由调用方处理
  }

  return '';
};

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
  mouse.x = (event.offsetX / renderer.domElement.clientWidth) * 2 - 1;
  mouse.y = -(event.offsetY / renderer.domElement.clientHeight) * 2 + 1;
  raycaster.setFromCamera(mouse, camera);
  intersects.length = 0; // Clear the intersects array
  raycaster.intersectObjects(scene.children, true, intersects);
  if (intersects.length > 0) {
    const position = intersects[0].point.clone();
    // centerCom = position 
    if (selectedModel.type === 2) {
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
            if (fE.fieldModel === field.object.uuid) {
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
    if (res.code === 200) {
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
  if (res.code === 200) {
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
    if (res.data === '没有通信栈') {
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
    if (res.code === 200) {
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
      if (res.code === 200) {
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
      if (res.code === 200) {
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
    if (res.code === 200) {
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
    if (res.code === 200) {
      parent.children.splice(index, 1);
      message.success('删除成功')
      loadProtocol()
    }
  })
}
//感知范围插件
const EngineOptions = ref([])
const sensorPluginChange = (value, data) => {
  // data 可能是 ref({}) 或 普通对象，兼容两种情况
  const isRef = data && typeof data === 'object' && 'value' in data;
  const target = isRef ? data.value : data;
  if (!value) {
    if (target) target.sensorCorePluginSettings = '{}';
    return;
  }
  const selectedItem = EngineOptions.value.find(item => item.value === value);
  const settings = JSON.stringify(selectedItem?.data || {}, null, 2);
  if (target) target.sensorCorePluginSettings = settings;
  // 添加缺失的 pluginSettings 更新逻辑，确保 GaeaScript2Editor 能正确响应
  if (selectedItem?.data?.pluginSettings) {
    domainConfig.value.sensorCorePluginSettings = selectedItem.data.pluginSettings;
  }
}

const fldmdsOptions = ref([])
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

const gaingraphOptions = ref([])
const pathOptions = ref([])
const ppgtOptions = ref([])
// 维护性优化：统一插件加载逻辑，确保过滤、标签和错误提示一致
const shouldIncludePlugin = (plugin = {}) => {
  const pluginName = plugin.pluginName || ''
  return !!pluginName && !pluginName.startsWith('lib') && !pluginName.endsWith('foo')
}
const buildPluginLabelWithNotes = (pluginName = '', settings = {}, prefix = '') => {
  let label = prefix
  if (settings.pluginNote) {
    label += ` (${settings.pluginNote})`
  }
  if (settings.pluginNoteI18n) {
    label += `(${settings.pluginNoteI18n})`
  }
  return `${label}${pluginName}`
}
const loadPluginsToRef = async ({ pluginType, targetRef, mapItem, errorMessage }) => {
  try {
    const res = await getPluginByType({ pluginType })
    if (res.code === 200) {
      const content = (res.data?.content || []).filter(shouldIncludePlugin)
      targetRef.value = content.map(mapItem)
    } else {
      message.error(errorMessage)
    }
  } catch (error) {
    message.error(errorMessage)
  }
}
const createPluginLoader = (options) => () => loadPluginsToRef(options)
const EngineFocus = createPluginLoader({
  pluginType: 'sensorcluster',
  targetRef: EngineOptions,
  errorMessage: '获取感知范围插件失败',
  mapItem: (plugin) => {
    const settings = plugin.pluginObjectSetting || {}
    return {
      value: plugin.pluginName,
      label: buildPluginLabelWithNotes(plugin.pluginName, settings),
      data: settings
    }
  }
})
const fldmdsFocus = createPluginLoader({
  pluginType: 'sensorfusionunit',
  targetRef: fldmdsOptions,
  errorMessage: '获取感知范围集合插件失败',
  mapItem: (plugin) => {
    const settings = plugin.pluginObjectSetting || {}
    return {
      value: plugin.pluginName,
      label: buildPluginLabelWithNotes(plugin.pluginName, settings),
      data: settings
    }
  }
})
const gaingraphFocus = createPluginLoader({
  pluginType: 'gaingraph',
  targetRef: gaingraphOptions,
  errorMessage: '获取增益图插件失败',
  mapItem: (plugin) => {
    const settings = plugin.pluginObjectSetting || {}
    const prefix = typeof settings.pluginIndex !== 'undefined' ? `[${settings.pluginIndex}]` : ''
    return {
      value: settings.pluginIndex,
      label: buildPluginLabelWithNotes(plugin.pluginName, settings, prefix)
    }
  }
})
const pathFocus = createPluginLoader({
  pluginType: 'pathplanner',
  targetRef: pathOptions,
  errorMessage: '获取路径生成器插件失败',
  mapItem: (plugin) => {
    const settings = plugin.pluginObjectSetting || {}
    const prefix = typeof settings.pluginIndex !== 'undefined' ? `[${settings.pluginIndex}]` : ''
    return {
      value: plugin.pluginName,
      label: buildPluginLabelWithNotes(plugin.pluginName, settings, prefix),
      data: settings
    }
  }
})
const ppgtFocus = createPluginLoader({
  pluginType: 'propagator',
  targetRef: ppgtOptions,
  errorMessage: '获取传播模型插件失败',
  mapItem: (plugin) => {
    const settings = plugin.pluginObjectSetting || {}
    const prefix = typeof settings.pluginIndex !== 'undefined' ? `[${settings.pluginIndex}]` : ''
    return {
      value: settings.pluginIndex,
      label: buildPluginLabelWithNotes(plugin.pluginName, settings, prefix)
    }
  }
})

const agentCampChange = async (data) => {
  let res = await getCampByCampId({ campSig: data })
  if (res.code === 200) {
    agentConfig.agentCampName = res.data.campName
  }
}

//删除任务路径点
const delPointLine = (item, data, index) => {
  wayPonintsDataConfig.wps.splice(index, 1)
  //更新点绘制路径
  updateWaypointLine(wayPonintsDataConfig.wps)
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

<style lang="less">
.three-container {
  width: 100%;
  height: 100%;
}
.ant-select-selection-item .option-delete-btn {
  display: none !important;
}
.ant-select-item-option-content .option-delete-btn {
  display: inline-flex;
}

.agentEditPage .leftSilde .ant-tree {
  background: none !important;
  color: #fff !important;
}

.agentEditPage .leftSilde .ant-tree .ant-tree-treenode-disabled .ant-tree-node-content-wrapper {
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
  margin: 0 auto;
}

.draggable-div:hover {
  transition: box-shadow 0.2s, border-color 0.2s;
  border-color: transparent;
  box-shadow: 0 1px 2px -2px rgba(0, 0, 0, 0.16), 0 3px 6px 0 rgba(0, 0, 0, 0.12), 0 5px 12px 4px rgba(0, 0, 0, 0.09);
}

.agentEditPage .leftSilde {
  /* width: 300px; */
  max-width: 37.5rem;
  border-right: 1px solid rgba(0, 0, 0, 0.12);
  display: inline-block;
  background: rgba(0, 0, 0, 0.5);
  text-align: left;
  position: absolute;
  top: 60px;
  left: 20px;
  z-index: 98;
  padding: 20px;
  max-height: 100%;
  overflow-y: auto;
  border-radius: 0.75rem;
}

.agentEditPage .leftSilde .ant-tree.ant-tree-directory .ant-tree-treenode:hover::before {
  background-color: #666 !important;
}

// .leftSilde .ant-tree.ant-tree-directory .ant-tree-treenode-selected:hover::before,
// .ant-tree.ant-tree-directory .ant-tree-treenode-selected::before {
//   background-color: #333 !important;
// }

.agentEditPage .leftSilde .ant-tree.ant-tree-block-node .ant-tree-list-holder-inner .ant-tree-node-content-wrapper {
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
  width: 100%;
  height: 180px;
  border-top: 1px solid rgba(0, 0, 0, 0.12);
  padding: 20px;
  display: flex;
  position: absolute;
  bottom: -50px;
  background-color: #fff;
  z-index: 999;
  overflow-x: auto;
  overflow-y: hidden;
  justify-content: space-between;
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

.agentEditPage .leftSilde .ant-tree .ant-tree-node-content-wrapper .ant-tree-iconEle {
  line-height: 1.25rem;
}

/* 修复树形组件中图标的垂直对齐问题 */
.agentEditPage .ant-tree img {
  vertical-align: middle !important;
  display: inline-block !important;
  margin-top: -2px !important;
}

/* 确保树节点内容的对齐 */
.agentEditPage .ant-tree .ant-tree-node-content-wrapper {
  display: flex !important;
  align-items: center !important;
  line-height: normal !important;
}

/* 确保树节点标题的对齐 */
.agentEditPage .ant-tree .ant-tree-title {
  display: flex !important;
  align-items: center !important;
  gap: 4px !important;
  line-height: normal !important;
}

/* 修复特定的图标容器对齐 */
.agentEditPage .ant-tree .ant-tree-iconEle {
  display: inline-flex !important;
  align-items: center !important;
  vertical-align: middle !important;
  line-height: 1 !important;
}

/* 强制所有树节点的图标和文字对齐 */
.agentEditPage .ant-tree .ant-tree-treenode {
  align-items: center !important;
}

.agentEditPage .ant-tree .ant-tree-treenode .ant-tree-node-content-wrapper {
  align-items: center !important;
  line-height: 22px !important;
}

/* 针对自定义图标插槽的特殊处理 */
.agentEditPage .ant-tree [slot] img,
.agentEditPage .ant-tree .ant-tree-iconEle img {
  vertical-align: middle !important;
  margin-top: 0 !important;
  display: inline-block !important;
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
.agentEditPage .ant-dropdown-trigger {
  display: flex;
  align-items: center;
}
</style>
