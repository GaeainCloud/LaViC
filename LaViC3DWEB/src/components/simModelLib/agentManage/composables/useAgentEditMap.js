import { ref } from 'vue'

export const useAgentEditMap = (options) => {
  const {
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
    findTreePOis,
    getItemByKey,
    AgentModelUrl,
    deepCopy,
    generateUniqueId,
    getSelectedModel,
    clearSelectedModel
  } = options

  const poiLabels = ref([])

  let viewers = null
  let lineEntity = null
  let checkPolygenIndex

  const hasViewer = () => Boolean(viewers)

  const removeEntityById = (id) => {
    if (!id) return
    if (!viewers || !viewers.entities) return
    try {
      viewers.entities.removeById(id)
    } catch (_) {}
  }

  const getEntityById = (id) => {
    if (!id) return null
    if (!viewers || !viewers.entities) return null
    try {
      return viewers.entities.getById(id)
    } catch (_) {
      return null
    }
  }

  const flyToDegrees = (lon, lat, height = 1000) => {
    if (!viewers || !viewers.camera) return
    try {
      viewers.camera.flyTo({
        destination: Cesium.Cartesian3.fromDegrees(lon, lat, height),
        orientation: { roll: 0.0 },
        duration: 2
      })
    } catch (_) {}
  }

  const updateEntityLabelText = (entityId, text) => {
    const entity = getEntityById(entityId)
    if (!entity || !entity.label) return
    entity.label.text = text
  }

  const cliReomoveGeoJsonData = () => {
    if (!viewers) return
    removeEntityById(pois.value.polygonEntityID)
    if (Array.isArray(pois.value.pointsEntitiesID)) {
      for (let id of pois.value.pointsEntitiesID) {
        removeEntityById(id)
      }
    }
    pois.value.poiGeoJSON = {}
  }

  const uploadgeoJsonBefore = (file) => {
    const reader = new FileReader()
    reader.onload = (e) => {
      try {
        const content = e.target.result
        const geojson = JSON.parse(content)
        pois.value.poiGeoJSON = geojson
        wayPRef.value.loadWayPoint(geojson.features[0].geometry.type)
        message.success('上传成功！')
      } catch (error) {
        console.error('Error reading file:', error)
      }
    }
    reader.readAsText(file)
    return false
  }

  const clearDraw = () => {
    Modal.confirm({
      title: () => '确认清除吗？',
      icon: () => createVNode(ExclamationCircleOutlined),
      content: () => '',
      okText: () => t('message.ok'),
      okType: 'danger',
      cancelText: () => t('message.cancel'),
      onOk () {
        if (!viewers) return
        if (isOODAofAxns.value === OODA_MODE.POI) {
          removeEntityById(pois.value.wayPointsEntityId)
          pois.value.isShowClearPOI = false
          pois.value.poiPoint = []
          pois.value.longitude = ''
          pois.value.latitude = ''
          pois.value.height = 15.2
        } else if (isOODAofAxns.value === OODA_MODE.WAYPOINTS) {
          removeEntityById(wayPonintsDataConfig.wayLineEntityID)
          if (Array.isArray(wayPonintsDataConfig.wayPointsEntityId)) {
            for (const wayPI of wayPonintsDataConfig.wayPointsEntityId) {
              removeEntityById(wayPI)
            }
          }
          removeEntityById(wayPonintsDataConfig.modelEntity)

          wayPonintsDataConfig.isShowClear = false
          wayPonintsDataConfig.wps = []
          wayPonintsDataConfig.pointLon = null
          wayPonintsDataConfig.pointLat = null
          wayPonintsDataConfig.pointHei = null
          wayPonintsDataConfig.pointReferenceHei = null
          wayPonintsDataConfig.pointNumber = null
        }
      },
      onCancel () {}
    })
  }

  const drawLine = () => {
    message.success('请在地图中点击以绘制任务路径，左击选择路径点，右键空白处退出')
    wayPonintsDataConfig.isShowClear = true
    wayPRef.value.showCheckMap('line')
  }

  const drawPoint = (num) => {
    if (num === 1) {
      message.success('请在地图中点击以绘制任务路径不动点')
      wayPonintsDataConfig.isShowClear = true
      let modelUrl = agentConfig.modelUrlSlim
        ? store.getters.getModelUrlList.find(model => model.sig === agentConfig.modelUrlSlim)?.url
        : null
      if (!modelUrl) {
        modelUrl = agentConfig.model.dimModelUrls[0].url
      }
      wayPRef.value.showCheckMap('waypointPoint', agentConfig.agentName || 'agent', 0, modelUrl)
    } else {
      message.success('请在地图中点击以绘制POI点')
      pois.value.isShowClearPOI = true
      pois.value.poiGeoJSON = {}
      wayPRef.value.showCheckMap('point', pois.value.poiName)
    }
  }

  const drawPoiArrow = () => {
    message.success('请在地图中点击以绘制POI点')
    pois.value.isShowClearPOI = true
    pois.value.poiGeoJSON = {}
    wayPRef.value.showCheckMap('arrow', pois.value.poiName, pois.value.poiDirection)
  }

  const linePointData = (data) => {
    data.height = 500
    wayPonintsDataConfig.isCheckLinePoint = true
    let minDistance = Infinity
    const position = new Cesium.Cartesian3(data.lng, data.lat)
    if (wayPonintsDataConfig.wps && wayPonintsDataConfig.wps.length > 0) {
      for (let i = 0; i < wayPonintsDataConfig.wps.length; i++) {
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
      }
    }
  }

  const calculatePolygonCenter = (coordinates, viewer, type) => {
    let totalX = 0
    let totalY = 0
    let totalZ = 0
    let count = 0
    coordinates.forEach(coord => {
      let cartesian = Cesium.Cartesian3.fromDegrees(coord[0], coord[1])
      totalX += cartesian.x
      totalY += cartesian.y
      totalZ += cartesian.z
      count++
    })

    let center = new Cesium.Cartesian3(totalX / count, totalY / count, totalZ / count)
    let cartographicCenter = Cesium.Cartographic.fromCartesian(center)
    let longitude = Cesium.Math.toDegrees(cartographicCenter.longitude)
    let latitude = Cesium.Math.toDegrees(cartographicCenter.latitude)
    let destination = Cesium.Cartesian3.fromDegrees(longitude, latitude, 1000)
    if (type !== 1) {
      viewer.camera.flyTo({
        destination: destination,
        orientation: { roll: 0.0 },
        duration: 2
      })
    }
    pois.value.poiPoint = [longitude, latitude]
    pois.value.longitude = longitude
    pois.value.latitude = latitude
    pois.value.height = 15.2
    return [longitude, latitude]
  }

  const drawGeoJson = (viewer, type, poisData) => {
    poisData.pointsEntitiesID = []
    viewers = viewer
    viewer.cesiumWidget.screenSpaceEventHandler.removeInputAction(
      Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK
    )

    switch (type) {
      case 'Point': {
        const features = Array.isArray(poisData.poiGeoJSON?.features) ? poisData.poiGeoJSON.features : []
        for (const feat of features) {
          if (feat?.geometry?.type !== 'Point') continue
          const c = feat.geometry.coordinates || []
          const lon = Number(c?.[0] ?? 0)
          const lat = Number(c?.[1] ?? 0)
          const hei = Number(c?.[2] ?? 0)
          const pos = Cesium.Cartesian3.fromDegrees(lon, lat, hei)
          const pointEntity = viewer.entities.add({
            position: pos,
            name: 'point',
            point: {
              pixelSize: 8,
              color: Cesium.Color.RED,
              disableDepthTestDistance: Number.POSITIVE_INFINITY
            }
          })
          poisData.pointsEntitiesID.push(pointEntity.id)
        }
        break
      }
      case 'MultiPoint': {
        let pointList = poisData.poiGeoJSON.features[0].geometry.coordinates[0]
        for (const iterator of pointList) {
          let pos = Cesium.Cartesian3.fromDegrees(iterator[0], iterator[1])
          viewer.entities.add({
            position: pos,
            name: 'point',
            point: {
              pixelSize: 8,
              color: Cesium.Color.RED,
              disableDepthTestDistance: Number.POSITIVE_INFINITY
            }
          })
        }
        break
      }
      case 'Polygon': {
        let polygenCopy = poisData.poiGeoJSON.features[0].geometry.coordinates[0]
        if (polygenCopy[0][0] === polygenCopy[polygenCopy.length - 1][0] && polygenCopy[0][1] == polygenCopy[polygenCopy.length - 1][1]) {
          polygenCopy.splice(-1, 1)
        }
        let polygonEntity = viewer.entities.add({
          polygon: {
            hierarchy: Cesium.Cartesian3.fromDegreesArray(polygenCopy.flat()),
            material: Cesium.Color.RED.withAlpha(0.4)
          }
        })
        poisData.polygonEntityID = polygonEntity.id
        let isEditing = false
        let selectedEntity = null
        polygenCopy.forEach((coord, index) => {
          const pointEntity = viewer.entities.add({
            position: Cesium.Cartesian3.fromDegrees(coord[0], coord[1]),
            point: {
              pixelSize: 10,
              color: Cesium.Color.YELLOW,
              outlineColor: Cesium.Color.BLACK,
              outlineWidth: 2,
              disableDepthTestDistance: Number.POSITIVE_INFINITY
            },
            vertexIndex: index
          })
          poisData.pointsEntitiesID.push(pointEntity.id)
        })
        const handler = new Cesium.ScreenSpaceEventHandler(viewer.scene.canvas)
        handler.setInputAction((click) => {
          const pickedObject = viewer.scene.pick(click.position)
          if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id) && pickedObject.id.vertexIndex !== undefined) {
            const editablePoint = pickedObject.id
            const cartesianPosition = editablePoint.position.getValue(viewer.clock.currentTime)
            const cartographicPosition = Cesium.Cartographic.fromCartesian(cartesianPosition)
            const longitude = Cesium.Math.toDegrees(cartographicPosition.longitude)
            const latitude = Cesium.Math.toDegrees(cartographicPosition.latitude)
            poisData.pointLon = longitude.toFixed(7)
            poisData.pointLat = latitude.toFixed(7)
            poisData.pointHei = 0
            for (let index = 0; index < polygenCopy.length; index++) {
              const element = polygenCopy[index]
              if (Number(element[0]).toFixed(7) === poisData.pointLon && Number(element[1]).toFixed(7) === poisData.pointLat) {
                checkPolygenIndex = index
                break
              }
            }
            message.success('双击左键开始编辑！')
            isCheckPolygenPoint.value = true
          } else {
            isCheckPolygenPoint.value = false
          }
        }, Cesium.ScreenSpaceEventType.LEFT_CLICK)
        handler.setInputAction((click) => {
          let pickedObject = viewer.scene.pick(click.position)
          if (Cesium.defined(pickedObject) && Cesium.defined(pickedObject.id)) {
            let entity = pickedObject.id
            if (entity.vertexIndex !== undefined) {
              isEditing = true
              message.success('点击右键结束绘制！')
              selectedEntity = entity
            }
          }
        }, Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK)
        handler.setInputAction((movement) => {
          if (isEditing && selectedEntity) {
            let cartesian = viewer.camera.pickEllipsoid(movement.endPosition, viewer.scene.globe.ellipsoid)
            if (cartesian) {
              selectedEntity.position = cartesian
              let vertexIndex = selectedEntity.vertexIndex
              let cartographic = Cesium.Cartographic.fromCartesian(cartesian)
              let longitude = Cesium.Math.toDegrees(cartographic.longitude).toFixed(7)
              let latitude = Cesium.Math.toDegrees(cartographic.latitude).toFixed(7)
              polygenCopy[vertexIndex] = [longitude, latitude]
              viewer.entities.removeById(poisData.polygonEntityID)
              let polygonEntity = viewer.entities.add({
                polygon: {
                  hierarchy: Cesium.Cartesian3.fromDegreesArray(polygenCopy.flat()),
                  material: Cesium.Color.RED.withAlpha(0.4)
                }
              })
              poisData.polygonEntityID = polygonEntity.id
            }
          }
        }, Cesium.ScreenSpaceEventType.MOUSE_MOVE)
        handler.setInputAction(() => {
          if (isEditing) {
            isEditing = false
            selectedEntity = null
            calculatePolygonCenter(polygenCopy, viewer, 1)
          }
        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK)
        calculatePolygonCenter(polygenCopy, viewer)
        break
      }
      default:
    }
  }

  const reloadPoiPoint = (viewer) => {
    viewers = viewer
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

  const poiPointDrawEdit = (viewer, poisData) => {
    if (poisData.poiPoint.length > 0) {
      viewer.cesiumWidget.screenSpaceEventHandler.removeInputAction(
        Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK
      )
      let color
      if (selectedKeys.value[0] === poisData.poiKey) {
        color = Cesium.Color.RED
      } else {
        color = Cesium.Color.BLUE
      }
      let wayPointsEntity
      if (poisData.poiDirection < 0) {
        wayPointsEntity = viewer.entities.add({
          position: Cesium.Cartesian3.fromDegrees(poisData.poiPoint[0], poisData.poiPoint[1], poisData.poiPoint[2]),
          point: { pixelSize: 8, color: color },
          label: {
            text: poisData.poiName,
            show: true,
            font: '20px sans-serif',
            fillColor: Cesium.Color.WHITE,
            outlineColor: Cesium.Color.BLACK,
            outlineWidth: 2,
            style: Cesium.LabelStyle.FILL_AND_OUTLINE,
            verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
            pixelOffset: new Cesium.Cartesian2(0, -20)
          }
        })
      } else {
        let modelMatrix = Cesium.Transforms.headingPitchRollToFixedFrame(
          Cesium.Cartesian3.fromDegrees(poisData.poiPoint[0], poisData.poiPoint[1], poisData.poiPoint[2]),
          new Cesium.HeadingPitchRoll(0, 0, 0)
        )
        wayPointsEntity = viewer.entities.add({
          position: Cesium.Cartesian3.fromDegrees(poisData.poiPoint[0], poisData.poiPoint[1], poisData.poiPoint[2]),
          model: {
            uri: '',
            modelMatrix: modelMatrix,
            color: color,
            scale: 1.0,
            minimumPixelSize: 10
          },
          label: {
            text: poisData.poiName,
            show: true,
            font: '20px sans-serif',
            fillColor: Cesium.Color.WHITE,
            outlineColor: Cesium.Color.BLACK,
            outlineWidth: 2,
            style: Cesium.LabelStyle.FILL_AND_OUTLINE,
            verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
            pixelOffset: new Cesium.Cartesian2(0, -20)
          }
        })
        let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(poisData.poiDirection), 0, 0)
        let orientation = Cesium.Transforms.headingPitchRollQuaternion(Cesium.Cartesian3.fromDegrees(poisData.poiPoint[0], poisData.poiPoint[1], poisData.poiPoint[2]), hpr)
        wayPointsEntity.orientation = orientation
      }
      poiLabels.value.push(wayPointsEntity.label)
      poisData.wayPointsEntityId = wayPointsEntity.id
      let point = poisData.poiPoint
      poisData.isShowClearPOI = true
      viewer.camera.flyTo({
        destination: Cesium.Cartesian3.fromDegrees(point[0], point[1], 1000),
        orientation: { roll: 0.0 },
        duration: 2
      })
      editReviewDrage(viewer)
    }
  }

  const editReviewDrage = (viewer) => {
    let isDragging = false
    let draggedEntity = null
    let wayId
    viewer.screenSpaceEventHandler.setInputAction((movement) => {
      const pickedObject = viewer.scene.pick(movement.position)
      if (!pickedObject) return
      for (const iterator of agentConfigArray[0].children[6].children) {
        if (iterator.parameters.wayPointsEntityId == pickedObject.id.id) {
          if (findTreePOis) findTreePOis(agentConfigArray[0].children, iterator.key, iterator.title)
          wayId = iterator.parameters.wayPointsEntityId
          pois.value = iterator.parameters
          isOODAofAxns.value = OODA_MODE.POI
          let entity = viewer.entities.getById(wayId)
          if (iterator.parameters.poiDirection < 0) {
            entity.point.color = Cesium.Color.RED
          } else {
            entity.model.color = Cesium.Color.RED
          }
          selectedKeys.value = [iterator.key]
          forLoopAgenPoiChangeColor(agentConfigArray[0].children[6].children)
          break
        }
      }
    }, Cesium.ScreenSpaceEventType.LEFT_CLICK)
    viewer.screenSpaceEventHandler.setInputAction((movement) => {
      const pickedObject = viewer.scene.pick(movement.position)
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
        draggedEntity = pickedObject.id
        isDragging = true
        message.success('点击右键结束绘制！')
      }
    }, Cesium.ScreenSpaceEventType.LEFT_DOUBLE_CLICK)
    viewer.screenSpaceEventHandler.setInputAction((movement) => {
      if (isDragging && draggedEntity) {
        const ray = viewer.camera.getPickRay(movement.endPosition)
        const cartesian = viewer.scene.globe.pick(ray, viewer.scene)
        if (cartesian) {
          draggedEntity.position = cartesian
        }
      }
    }, Cesium.ScreenSpaceEventType.MOUSE_MOVE)
    viewer.screenSpaceEventHandler.setInputAction(() => {
      if (isDragging) {
        isDragging = false
        const cartesian = draggedEntity.position.getValue(Cesium.JulianDate.now())
        const cartographic = Cesium.Cartographic.fromCartesian(cartesian)
        const longitude = Cesium.Math.toDegrees(cartographic.longitude)
        const latitude = Cesium.Math.toDegrees(cartographic.latitude)
        pois.value.latitude = latitude.toFixed(7)
        pois.value.longitude = longitude.toFixed(7)
        pois.value.poiPoint = [pois.value.longitude, pois.value.latitude, pois.value.height]
        draggedEntity = null
      }
    }, Cesium.ScreenSpaceEventType.RIGHT_CLICK)
  }

  const initMapViewer = (viewer, type) => {
    viewers = viewer
    if (type === 'wayPoint') {
      wayPointReload(viewer)
    } else if (type === 'poi') {
      reloadPoiPoint(viewer)
    } else {
      drawGeoJson(viewer, type, pois.value)
    }
  }

  const wayPointsLineData = (lineData, pointsE, lineE, viewer, pointInfo) => {
    viewers = viewer
    if (pointsE && Array.isArray(pointsE) && pointsE.length > 0) {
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
          wpsCore: lineItem,
          pitch: 0,
          roll: 0,
          speed: 0,
          useExt: 0,
          yaw: 0,
          yawEx: 0
        })
      }
      for (let index = 0; index < wayPonintsDataConfig.wps.length; index++) {
        const element = wayPonintsDataConfig.wps[index]
        element.longitude = element.wpsCore[0].toFixed(7)
        element.latitude = element.wpsCore[1].toFixed(7)
        element.height = element.wpsCore[2]
        element.pointReferenceHei = 1
        element.number = index === 0 ? 0 : wayPonintsDataConfig.wps[index - 1].number + 10
      }
      canvasAddModel()
      forLoopAgenWayPointChangeColor(agentConfigArray[0].children[5].children)
    } else if (lineData.point.length > 0) {
      if (isOODAofAxns.value === OODA_MODE.POI) {
        canvasPoiFunc(lineData, pointsE, viewer)
      } else {
        wayPonintsDataConfig.wps.push({
          wpsCore: [lineData.point[0].longitude, lineData.point[0].latitude, lineData.point[0].height, 1, 0],
          longitude: lineData.point[0].longitude.toFixed(7),
          latitude: lineData.point[0].latitude.toFixed(7),
          height: lineData.point[0].height,
          pointReferenceHei: 1,
          number: wayPonintsDataConfig.wps.length * 10,
          pitch: 0,
          roll: 0,
          speed: 0,
          useExt: 0,
          yaw: 0,
          yawEx: 0
        })
        if (pointsE && pointsE.id) {
          wayPonintsDataConfig.wayPointsEntityId = wayPonintsDataConfig.wayPointsEntityId || []
          wayPonintsDataConfig.wayPointsEntityId.push(pointsE.id)
        }
        message.success(`任务路径不动点绘制完成: ${pointInfo.longitude.toFixed(7)}, ${pointInfo.latitude.toFixed(7)}`)
        canvasAddModel()
        forLoopAgenWayPointChangeColor(agentConfigArray[0].children[5].children)
      }
    }
    wayPointsIndex.value = null
  }

  const canvasPoiFunc = (lineData, pointsE, viewer, num) => {
    poiLabels.value.push(pointsE.label)
    if (!num) {
      pois.value.longitude = lineData.point[lineData.point.length - 1].position[0].toFixed(7)
      pois.value.latitude = lineData.point[lineData.point.length - 1].position[1].toFixed(7)
      pois.value.height = 15.2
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

  const wayPointReload = (viewer) => {
    for (const wapsTree of agentConfigArray[0].children[5].children) {
      wapsTree.parameters.wayPointsEntityId = []
      let wayPointId = []
      const pointList = []
      if (!wapsTree.parameters.wps) return
      let allSamePosition = true
      const firstPoint = wapsTree.parameters.wps[0]
      for (let i = 1; i < wapsTree.parameters.wps.length; i++) {
        const point = wapsTree.parameters.wps[i]
        if (point.longitude !== firstPoint.longitude || point.latitude !== firstPoint.latitude || point.height !== firstPoint.height) {
          allSamePosition = false
          break
        }
      }
      for (let index = 0; index < wapsTree.parameters.wps.length; index++) {
        const element = wapsTree.parameters.wps[index]
        let longitude = element.longitude
        let latitude = element.latitude
        let height = element.height
        if (allSamePosition && index > 0) {
          longitude += 0.0000001 * index
          latitude += 0.0000001 * index
        }
        const cart = Cesium.Cartesian3.fromDegrees(longitude, latitude, height)
        let pointWay = viewer.entities.add({
          position: cart,
          point: { pixelSize: 8, color: Cesium.Color.BLUE }
        })
        pointList.push(pointWay)
        wayPointId.push(pointWay)
      }
      if (pointList.length < 2 || allSamePosition) {
        wapsTree.parameters.wayLineEntityID = null
      } else {
        let wayLineEntity = viewer.entities.add({
          polyline: {
            positions: new Cesium.CallbackProperty(() => {
              return pointList.map(point => point.position.getValue(Cesium.JulianDate.now()))
            }, false),
            width: 2,
            material: Cesium.Color.RED,
            clampToGround: false
          }
        })
        wapsTree.parameters.wayLineEntityID = wayLineEntity.id
      }
      for (const wayPE of wayPointId) {
        wapsTree.parameters.wayPointsEntityId.push(wayPE.id)
      }
      if (wayPointId.length > 0) {
        wapsTree.parameters.isShowClear = true
      }
    }
  }

  const forLoopAgenWayPointChangeColor = (data) => {
    for (const iterator of data) {
      if (iterator.parameters) {
        if (iterator.parameters.wpsKey !== '') {
          if (selectedKeys.value[0] !== iterator.parameters.wpsKey) {
            if (iterator.parameters.wayPointsEntityId) {
              let Lineentity = getEntityById(iterator.parameters.wayLineEntityID)
              if (Lineentity) Lineentity.polyline.material = Cesium.Color.YELLOW
              for (const wayPItem of iterator.parameters.wayPointsEntityId) {
                let entity = getEntityById(wayPItem)
                if (entity) entity.point.color = Cesium.Color.GREEN
              }
            }
          }
        } else {
          let key = selectedKeys.value[0]
          let targetItem = getItemByKey ? getItemByKey(key) : null
          if (iterator.parameters.wayLineEntityID) {
            let Lineentity = getEntityById(iterator.parameters.wayLineEntityID)
            if (Lineentity) {
              if (targetItem && iterator.parameters.wayLineEntityID === targetItem.parameters.wayLineEntityID) {
                Lineentity.polyline.material.color = Cesium.Color.RED
              } else {
                Lineentity.polyline.material.color = Cesium.Color.YELLOW
              }
            }
            for (const wayPItem of iterator.parameters.wayPointsEntityId) {
              let entity = getEntityById(wayPItem)
              if (!entity) continue
              if (targetItem && iterator.parameters.wayLineEntityID === targetItem.parameters.wayLineEntityID) {
                entity.point.color = Cesium.Color.BLUE
              } else {
                entity.point.color = Cesium.Color.GREEN
              }
            }
          }
        }
      }
    }
  }

  const forLoopAgenPoiChangeColor = (data) => {
    for (const iterator of data) {
      if (iterator.parameters) {
        if (iterator.parameters.poiKey !== '') {
          if (selectedKeys.value[0] !== iterator.parameters.poiKey) {
            if (iterator.parameters.wayPointsEntityId) {
              let entity = getEntityById(iterator.parameters.wayPointsEntityId)
              if (!entity) continue
              if (iterator.parameters.poiDirection < 0) {
                entity.point.color = Cesium.Color.BLUE
              } else {
                entity.model.color = Cesium.Color.BLUE
              }
            }
          }
        } else {
          let key = selectedKeys.value[0]
          let targetItem = getItemByKey ? getItemByKey(key) : null
          if (iterator.parameters.wayPointsEntityId) {
            let entity = getEntityById(iterator.parameters.wayPointsEntityId)
            if (!entity) continue
            const isCurrent = targetItem && iterator.parameters.wayPointsEntityId === targetItem.parameters.wayPointsEntityId
            if (isCurrent) {
              if (iterator.parameters.poiDirection < 0) {
                entity.point.color = Cesium.Color.RED
              } else {
                entity.model.color = Cesium.Color.RED
              }
            } else {
              if (iterator.parameters.poiDirection < 0) {
                entity.point.color = Cesium.Color.BLUE
              } else {
                entity.model.color = Cesium.Color.BLUE
              }
            }
          }
        }
      }
    }
  }

  const canvasAddModel = () => {
    if (!viewers) return
    if (wayPonintsDataConfig.wps.length > 0) {
      if (wayPonintsDataConfig.modelEntity) {
        removeEntityById(wayPonintsDataConfig.modelEntity)
        wayPonintsDataConfig.modelEntity = null
      }
      const modelEntity = viewers.entities.add({
        position: Cesium.Cartesian3.fromDegrees(wayPonintsDataConfig.wps[0].longitude, wayPonintsDataConfig.wps[0].latitude, wayPonintsDataConfig.wps[0].height),
        model: {
          uri: AgentModelUrl.value,
          scale: 1.0,
          minimumPixelSize: 128,
          maximumScale: 20000
        }
      })
      wayPonintsDataConfig.modelEntity = modelEntity.id
      if (wayPonintsDataConfig.wps.length < 2) return
      let point1 = Cesium.Cartesian3.fromDegrees(wayPonintsDataConfig.wps[0].longitude, wayPonintsDataConfig.wps[0].latitude, wayPonintsDataConfig.wps[0].height)
      let point2 = Cesium.Cartesian3.fromDegrees(wayPonintsDataConfig.wps[1].longitude, wayPonintsDataConfig.wps[1].latitude, wayPonintsDataConfig.wps[1].height)
      let direction = Cesium.Cartesian3.subtract(point1, point2, new Cesium.Cartesian3())
      direction = Cesium.Cartesian3.normalize(direction, new Cesium.Cartesian3())
      let right = Cesium.Cartesian3.cross(direction, Cesium.Cartesian3.UNIT_Z, new Cesium.Cartesian3())
      right = Cesium.Cartesian3.normalize(right, right)
      let up = Cesium.Cartesian3.cross(right, direction, new Cesium.Cartesian3())
      let rotationMatrix = new Cesium.Matrix3()
      Cesium.Matrix3.setColumn(rotationMatrix, 0, right, rotationMatrix)
      Cesium.Matrix3.setColumn(rotationMatrix, 1, direction, rotationMatrix)
      Cesium.Matrix3.setColumn(rotationMatrix, 2, up, rotationMatrix)
      let orientation = Cesium.Quaternion.fromRotationMatrix(rotationMatrix)
      let pitch = Cesium.Math.toRadians(25)
      let hpr = new Cesium.HeadingPitchRoll(0, pitch, 0)
      let pitchQuaternion = Cesium.Quaternion.fromHeadingPitchRoll(hpr)
      orientation = Cesium.Quaternion.multiply(orientation, pitchQuaternion, new Cesium.Quaternion())
      modelEntity.orientation = orientation
    }
  }

  const changeWayPointLine = (num, value, index) => {
    if (!viewers) return
    if (isOODAofAxns.value === OODA_MODE.WAYPOINTS) {
      if (num === 1) {
        wayPonintsDataConfig.wps[index].wpsCore[0] = value
      } else if (num === 2) {
        wayPonintsDataConfig.wps[index].wpsCore[1] = value
      } else if (num === 3) {
        wayPonintsDataConfig.wps[index].wpsCore[2] = value
      } else if (num === 4) {
        wayPonintsDataConfig.wps[index].wpsCore[3] = value
      } else if (num === 5) {
        wayPonintsDataConfig.wps[index].wpsCore[4] = value
      }
      let pos = Cesium.Cartesian3.fromDegrees(wayPonintsDataConfig.wps[index].longitude, wayPonintsDataConfig.wps[index].latitude, wayPonintsDataConfig.wps[index].height)
      let entity = viewers.entities.getById(wayPonintsDataConfig.wayPointsEntityId[index])
      if (entity) entity.position = pos
      if (index === 0) {
        let model = viewers.entities.getById(wayPonintsDataConfig.modelEntity)
        if (model) model.position = pos
      }
      if (lineEntity) {
        const longitude = Cesium.Math.toRadians(wayPonintsDataConfig.wps[index].wpsCore[0])
        const latitude = Cesium.Math.toRadians(wayPonintsDataConfig.wps[index].wpsCore[1])
        const height = Number(wayPonintsDataConfig.wps[index].wpsCore[2])
        lineEntity.polyline.positions = [
          Cesium.Cartesian3.fromRadians(longitude, latitude, 0),
          Cesium.Cartesian3.fromRadians(longitude, latitude, height)
        ]
      }
    } else if (isOODAofAxns.value === OODA_MODE.POI) {
      if (isCheckPolygenPoint.value) {
        pois.value.pointsEntitiesID = []
        let polygenCopy = pois.value.poiGeoJSON.features[0].geometry.coordinates[0]
        polygenCopy[checkPolygenIndex] = [Number(pois.value.pointLon), Number(pois.value.pointLat)]
        viewers.entities.add({
          polygon: {
            hierarchy: Cesium.Cartesian3.fromDegreesArray(polygenCopy.flat()),
            material: Cesium.Color.RED.withAlpha(0.5)
          }
        })
        polygenCopy.forEach((coord, index) => {
          const pointEntity = viewers.entities.add({
            position: Cesium.Cartesian3.fromDegrees(coord[0], coord[1]),
            point: {
              pixelSize: 10,
              color: Cesium.Color.YELLOW,
              outlineColor: Cesium.Color.BLACK,
              outlineWidth: 2
            },
            vertexIndex: index
          })
          pois.value.pointsEntitiesID.push(pointEntity.id)
        })
      } else {
        if (pois.value.wayPointsEntityId) {
          if (pois.value.poiPoint && pois.value.poiPoint.length > 0) {
            let pos = Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, pois.value.height)
            let entity = viewers.entities.getById(pois.value.wayPointsEntityId)
            if (entity) entity.position = pos
          }
        } else {
          let id = new Date().getTime()
          if (pois.value.longitude && pois.value.latitude) {
            let position = Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, pois.value.height)
            let entity
            if (pois.value.poiDirection < 0) {
              entity = viewers.entities.add({
                position: position,
                name: 'point',
                id: id,
                point: { pixelSize: 8, color: Cesium.Color.RED },
                label: {
                  text: pois.value.poiName,
                  show: true,
                  font: '20px sans-serif',
                  fillColor: Cesium.Color.WHITE,
                  outlineColor: Cesium.Color.BLACK,
                  outlineWidth: 2,
                  style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                  verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
                  pixelOffset: new Cesium.Cartesian2(0, -20)
                }
              })
            } else {
              let modelMatrix = Cesium.Transforms.headingPitchRollToFixedFrame(
                position,
                new Cesium.HeadingPitchRoll(0, 0, 0)
              )
              entity = viewers.entities.add({
                position: position,
                id: id,
                model: {
                  uri: '',
                  modelMatrix: modelMatrix,
                  color: Cesium.Color.RED,
                  scale: 1.0,
                  minimumPixelSize: 10
                },
                label: {
                  text: pois.value.poiName,
                  show: true,
                  font: '20px sans-serif',
                  fillColor: Cesium.Color.WHITE,
                  outlineColor: Cesium.Color.BLACK,
                  outlineWidth: 2,
                  style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                  verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
                  pixelOffset: new Cesium.Cartesian2(0, -20)
                }
              })
            }
            poiLabels.value.push(entity.label)
            const pointData = { lineData: { point: [pois.value.longitude, pois.value.latitude, pois.value.height] } }
            canvasPoiFunc(pointData, id, viewers, 1)
            pois.value.isShowClearPOI = true
          }
        }
        viewers.camera.flyTo({
          destination: Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, 2000),
          orientation: { roll: 0.0 },
          duration: 2
        })
      }
    }
  }

  const changeDirection = () => {
    if (!viewers) return
    let position = Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, pois.value.height)
    let id = deepCopy(pois.value.wayPointsEntityId)
    removeEntityById(id)
    if (pois.value.isPoiDirection) {
      pois.value.poiDirection = 0
      let modelMatrix = Cesium.Transforms.headingPitchRollToFixedFrame(
        position,
        new Cesium.HeadingPitchRoll(0, 0, 0)
      )
      viewers.entities.add({
        position: position,
        id: id,
        model: {
          uri: '',
          modelMatrix: modelMatrix,
          color: Cesium.Color.RED,
          scale: 1.0,
          minimumPixelSize: 10
        },
        label: {
          text: pois.value.poiName,
          show: true,
          font: '20px sans-serif',
          fillColor: Cesium.Color.WHITE,
          outlineColor: Cesium.Color.BLACK,
          outlineWidth: 2,
          style: Cesium.LabelStyle.FILL_AND_OUTLINE,
          verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
          pixelOffset: new Cesium.Cartesian2(0, -20)
        }
      })
    } else {
      pois.value.poiDirection = -1
      viewers.entities.add({
        position: position,
        name: 'point',
        id: id,
        point: { pixelSize: 8, color: Cesium.Color.RED },
        label: {
          text: pois.value.poiName,
          show: true,
          font: '20px sans-serif',
          fillColor: Cesium.Color.WHITE,
          outlineColor: Cesium.Color.BLACK,
          outlineWidth: 2,
          style: Cesium.LabelStyle.FILL_AND_OUTLINE,
          verticalOrigin: Cesium.VerticalOrigin.BOTTOM,
          pixelOffset: new Cesium.Cartesian2(0, -20)
        }
      })
    }
  }

  const isDirection = () => {
    if (!viewers) return
    let positon
    if (pois.value.longitude) {
      positon = Cesium.Cartesian3.fromDegrees(pois.value.longitude, pois.value.latitude, pois.value.height)
    } else {
      positon = Cesium.Cartesian3.fromDegrees(113.282893525957, 23.375968549577436, 15.2)
    }
    let entity = getEntityById(pois.value.wayPointsEntityId)
    if (entity) {
      let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(pois.value.poiDirection), 0, 0)
      let orientation = Cesium.Transforms.headingPitchRollQuaternion(positon, hpr)
      entity.orientation = orientation
    }
  }

  const mapDrop = (event) => {
    event.preventDefault()
    try {
      const selectedModel = getSelectedModel?.()
      if (!selectedModel || selectedModel.type !== 2) return
      let longitude = null; let latitude = null; let height = null
      try {
        const viewer = viewers || (store && store.getters && store.getters.getMapViewer) || window.$viewer
        if (viewer && viewer.scene && viewer.camera) {
          const rectSource = viewer.container || viewer.canvas || (viewer.scene && viewer.scene.canvas)
          if (rectSource && rectSource.getBoundingClientRect) {
            const rect = rectSource.getBoundingClientRect()
            const x = event.clientX - rect.left
            const y = event.clientY - rect.top
            const position = new Cesium.Cartesian2(x, y)
            let cartesian
            if (Cesium.defined(viewer.scene.globe)) {
              const ray = viewer.camera.getPickRay(position)
              if (ray) {
                cartesian = viewer.scene.globe.pick(ray, viewer.scene)
              }
            }
            if (!cartesian && viewer.scene.pickPositionSupported) {
              cartesian = viewer.scene.pickPosition(position)
            }
            if (cartesian) {
              const cartographic = Cesium.Cartographic.fromCartesian(cartesian)
              longitude = Cesium.Math.toDegrees(cartographic.longitude)
              latitude = Cesium.Math.toDegrees(cartographic.latitude)
              height = cartographic.height || 0
            }
          }
        }
      } catch (e) {}

      const fieldKey = generateUniqueId('field')
      const sensorKey = generateUniqueId('radar')

      const sensorData = deepCopy(selectedModel.data.smds[0] || {})
      const defLon = Number(sensorData.offsetx || 0)
      const defLat = Number(sensorData.offsety || 0)
      const defH = Number(sensorData.offsetz || 0)
      sensorData.offsetx = (longitude != null ? Number(longitude) : defLon).toFixed(7)
      sensorData.offsety = (latitude != null ? Number(latitude) : defLat).toFixed(7)
      sensorData.offsetz = (height != null ? Number(height) : defH).toFixed(2)

      const fieldData = {
        fldmdkey: '',
        fldmdName: '感知范围集合' + agentConfigArray[0].children[3].children.length,
        fldmdNameI18n: 'Field',
        fldmdkwd: '',
        i18nLabels: [{
          uuid: '752B07DC-1578-7DD6-D759-F5DB87D10A04',
          transtgt: 'fldmdNameI18n'
        }],
        offsetx: sensorData.offsetx,
        offsety: sensorData.offsety,
        offsetz: sensorData.offsetz,
        orient: 0,
        passive: true,
        smds: [sensorData]
      }

      agentConfigArray[0].children[3].children.push({
        title: fieldData.fldmdName,
        key: fieldKey,
        fieldData,
        children: [{
          title: selectedModel.name,
          key: sensorKey,
          data: sensorData,
          position: [Number(sensorData.offsetx), Number(sensorData.offsety), Number(sensorData.offsetz)]
        }]
      })

      expandedKeys.value.push(agentConfigArray[0].children[3].key)
      expandedKeys.value.push(fieldKey)
      selectedKeys.value = [fieldKey]

      isAddAgent.value = true
      isOODAofAxns.value = OODA_MODE.DOMAIN
      dataNameShow.value = selectedModel.name

      clearSelectedModel?.()
      message.success('已在地图中添加感知范围集合与单个感知范围')
    } catch (err) {
      console.error('地图拖拽添加感知范围失败:', err)
    }
  }

  const handleModeChange = (newOODA, oldOODA) => {
    if (newOODA === OODA_MODE.WAYPOINTS) {
      wayPRef.value?.loadWayPoint?.('wayPoint')
    } else if (newOODA === OODA_MODE.POI) {
      if (!hasViewer()) {
        wayPRef.value?.loadWayPoint?.('poi')
      }
    }
    if (newOODA !== OODA_MODE.POI) {
      poiLabels.value = []
    }
  }

  const handleSelectPoiNode = (poisData) => {
    if (!poisData || !viewers) return
    if (poisData.poiPoint && poisData.poiPoint.length > 0) {
      const point = poisData.poiPoint
      pois.value.isShowClearPOI = true
      const destination = Cesium.Cartesian3.fromDegrees(point[0], point[1], 1000)
      if (poisData.wayPointsEntityId) {
        let entity = getEntityById(poisData.wayPointsEntityId)
        if (entity) {
          if (poisData.poiDirection < 0) {
            entity.point.color = Cesium.Color.RED
          } else {
            entity.model.color = Cesium.Color.RED
          }
        }
      }
      forLoopAgenPoiChangeColor(agentConfigArray[0].children[6].children)
      viewers.camera.flyTo({
        destination,
        orientation: { roll: 0.0 },
        duration: 2
      })
    }
  }

  const handleSelectWaypointsNode = (wpsData) => {
    if (!wpsData || !viewers) return
    if (wpsData.wps && wpsData.wps.length > 0) {
      const destination = Cesium.Cartesian3.fromDegrees(wpsData.wps[0].longitude, wpsData.wps[0].latitude, wpsData.wps[0].height + 7000)
      viewers.camera.flyTo({
        destination,
        orientation: { roll: 0.0 },
        duration: 2
      })
    }
    if (wpsData.wayLineEntityID) {
      for (const wayPItem of wpsData.wayPointsEntityId) {
        let entity = getEntityById(wayPItem)
        if (entity) entity.point.color = Cesium.Color.BLUE
      }
      let Lineentity = getEntityById(wpsData.wayLineEntityID)
      if (Lineentity) Lineentity.polyline.material = Cesium.Color.RED
      forLoopAgenWayPointChangeColor(agentConfigArray[0].children[5].children)
      canvasAddModel()
    }
  }

  const updateWaypointLine = (data) => {
    if (!viewers) return
    if (!Array.isArray(data)) return

    if (data.length > 1) {
      removeEntityById(wayPonintsDataConfig.wayLineEntityID)
      if (Array.isArray(wayPonintsDataConfig.wayPointsEntityId)) {
        for (const wayPI of wayPonintsDataConfig.wayPointsEntityId) {
          removeEntityById(wayPI)
        }
      }

      wayPonintsDataConfig.wayLineEntityID = ''
      wayPonintsDataConfig.wayPointsEntityId = []

      const pointEntities = []
      const lineCoordinates = []

      data.forEach((point, idx) => {
        const lon = Number(point?.wpsCore?.[0] ?? point?.longitude ?? 0)
        const lat = Number(point?.wpsCore?.[1] ?? point?.latitude ?? 0)
        const pointEntity = viewers.entities.add({
          position: Cesium.Cartesian3.fromDegrees(lon, lat),
          point: {
            pixelSize: 10,
            color: Cesium.Color.BLUE,
            disableDepthTestDistance: Number.POSITIVE_INFINITY
          }
        })
        pointEntities.push(pointEntity.id)

        if (idx > 0) {
          const prev = data[idx - 1]
          const prevLon = Number(prev?.longitude ?? prev?.wpsCore?.[0] ?? 0)
          const prevLat = Number(prev?.latitude ?? prev?.wpsCore?.[1] ?? 0)
          lineCoordinates.push(Cesium.Cartesian3.fromDegrees(prevLon, prevLat))
          lineCoordinates.push(Cesium.Cartesian3.fromDegrees(Number(point.longitude ?? lon), Number(point.latitude ?? lat)))
        }
      })

      if (lineCoordinates.length > 0) {
        const lineEntity = viewers.entities.add({
          polyline: {
            positions: lineCoordinates,
            width: 2,
            material: Cesium.Color.RED,
            depthFailMaterial: Cesium.Color.RED
          }
        })
        wayPonintsDataConfig.wayLineEntityID = lineEntity.id
      }

      wayPonintsDataConfig.wayPointsEntityId = pointEntities
      canvasAddModel()
    } else {
      removeEntityById(wayPonintsDataConfig.wayLineEntityID)
      if (Array.isArray(wayPonintsDataConfig.wayPointsEntityId)) {
        for (const wayPI of wayPonintsDataConfig.wayPointsEntityId) {
          removeEntityById(wayPI)
        }
      }
      removeEntityById(wayPonintsDataConfig.modelEntity)

      wayPonintsDataConfig.isShowClear = false
      wayPonintsDataConfig.wps = []
      wayPonintsDataConfig.pointLon = null
      wayPonintsDataConfig.pointLat = null
      wayPonintsDataConfig.pointHei = null
      wayPonintsDataConfig.pointReferenceHei = null
      wayPonintsDataConfig.pointNumber = null
    }
  }

  return {
    poiLabels,
    hasViewer,
    removeEntityById,
    getEntityById,
    flyToDegrees,
    updateEntityLabelText,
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
    updateWaypointLine
  }
}
