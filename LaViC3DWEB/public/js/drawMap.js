export default class Draw {
    lineEntity = null
    pointEntities = []
    circleEntity = null
    polygonEntity = null
    constructor(viewer, config) {
            /**cesium实例对象 */
            this.viewer = viewer
                /**绘制要素的相关配置
                 * 默认配置
                 * {
                    borderColor: Cesium.Color.BLUE,  边框颜色
                    borderWidth: 2, 边框宽度
                    material: Cesium.Color.GREEN.withAlpha(0.5),填充材质
                }
                */
            this.config = {
                    borderColor: Cesium.Color.WHITE,
                    // borderWidth: 2,
                    material: Cesium.Color.GREEN.withAlpha(0.3),
                }
                /**存贮绘制的数据 坐标 */
            this.infoDetail = { point: [], line: [], rectangle: [], circle: [], planeSelf: [], arrow: [] }
            this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas)
            this.drawCompleteCallback = config; // 添加回调函数属性
        }
        /******* 
         * @function: function
         * @return {*}
         * @author: xk
         * @description: 绘制图标点数据
         */
    drawIconPoint() {
        this.viewer.entities.removeAll()
        this.handler.destroy()
        this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas)
        this.handler.setInputAction((click) => {
            /**点击位置笛卡尔坐标 */
            let cartesian = this.viewer.camera.pickEllipsoid(click.position, this.viewer.scene.globe.ellipsoid)
            if (!cartesian) {
                // 如果点击位置不在地球上，那么直接返回
                return;
            }
            /**笛卡尔转弧度坐标 */
            let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic())
                /**点击位置经度 */
            let lng = Cesium.Math.toDegrees(cartographic.longitude)
                /**点击位置维度 */
            let lat = Cesium.Math.toDegrees(cartographic.latitude)
                /**实体的唯一标注 */
            let id = new Date().getTime()
            this.viewer.entities.add({
                position: Cesium.Cartesian3.fromDegrees(lng, lat, 0),
                name: 'point',
                id: id,
                // 暂无这个图片，如果点击后无图标，可以再新增图标
                billboard: {
                    image: 'public/img/points.png',
                    width: 32, // 图标宽度
                    height: 32 // 图标高度 
                }
            })
            this.pointEntityId = id;
            this.infoDetail.point.push({ id: id, position: [lng, lat] })
                // 销毁当前 handler
            this.handler.destroy();
            if (typeof this.drawCompleteCallback === 'function') {
                this.drawCompleteCallback(this.infoDetail);
            }
        }, Cesium.ScreenSpaceEventType.LEFT_CLICK)

        this.handler.setInputAction((click) => {
            // 销毁当前 handler
            this.handler.destroy();
        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK)
    }

    // 绘制任务路径单独点（包含三维模型）
    drawWaypointPoint(name, modelUrl) {
        this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas)
        this.handler.setInputAction(async (click) => {
            /**点击位置笛卡尔坐标 */
            let cartesian = this.viewer.camera.pickEllipsoid(click.position, this.viewer.scene.globe.ellipsoid)
            if (!cartesian) {
                // 如果点击位置不在地球上，那么直接返回
                return;
            }
            /**笛卡尔转弧度坐标 */
            let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic())
            /**点击位置经度 */
            let lng = Cesium.Math.toDegrees(cartographic.longitude)
            /**点击位置纬度 */
            let lat = Cesium.Math.toDegrees(cartographic.latitude)
            /**高度 */
            let height = cartographic.height || 0

            /**实体的唯一标注 */
            let id = name ? name + 'WaypointPoint' + new Date().getTime() : 'WaypointPoint' + new Date().getTime()
            
            // 创建点实体
            let pointEntity = this.viewer.entities.add({
                position: Cesium.Cartesian3.fromDegrees(lng, lat, height),
                name: 'waypointPoint',
                id: id,
                point: {
                    pixelSize: 10,
                    color: Cesium.Color.BLUE,
                    heightReference: Cesium.HeightReference.CLAMP_TO_GROUND
                }
            })

            // 添加标签
            // let labelEntity = this.viewer.entities.add({
            //     position: Cesium.Cartesian3.fromDegrees(lng, lat, height),
            //     name: 'waypointPointLabel',
            //     id: id + 'label',
            //     label: {
            //         text: '任务点',
            //         fillColor: Cesium.Color.WHITE,
            //         backgroundColor: Cesium.Color.BLACK,
            //         font: '14px sans-serif',
            //         style: Cesium.LabelStyle.FILL_AND_OUTLINE,
            //         outlineWidth: 2,
            //         pixelOffset: new Cesium.Cartesian2(0, -30)
            //     }
            // })

            // 如果提供了模型URL，则加载三维模型
            let modelEntity = null
            if (modelUrl) {
                try {
                    // 创建模型的位置和朝向矩阵
                    let hpr = new Cesium.HeadingPitchRoll(0, Cesium.Math.toRadians(0), 0)
                    let orientation = Cesium.Transforms.headingPitchRollToFixedFrame(
                        Cesium.Cartesian3.fromDegrees(lng, lat, height), 
                        hpr
                    )

                    // 添加三维模型
                    modelEntity = await this.viewer.scene.primitives.add(
                        await Cesium.Model.fromGltfAsync({
                            url: modelUrl,
                            id: id + 'Model',
                            name: 'waypointModel',
                            modelMatrix: orientation,
                            minimumPixelSize: 64,
                            maximumScale: 20000,
                        })
                    )
                } catch (error) {
                    console.warn('加载三维模型失败:', error)
                }
            }

            // 保存点信息
            let pointInfo = {
                id: id,
                position: [lng, lat, height],
                longitude: lng,
                latitude: lat,
                height: height,
                pointEntity: pointEntity,
                // labelEntity: labelEntity,
                modelEntity: modelEntity
            }

            this.infoDetail.point.push(pointInfo)
            this.pointEntities.push(pointEntity)

            // 销毁当前 handler
            this.handler.destroy();
            
            if (typeof this.drawCompleteCallback === 'function') {
                this.drawCompleteCallback(this.infoDetail, pointEntity, null, pointInfo);
            }
        }, Cesium.ScreenSpaceEventType.LEFT_CLICK)

        this.handler.setInputAction((click) => {
            // 右键取消绘制
            this.handler.destroy();
        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK)
    }

    //绘制箭头
    drawArrow(name, direction) {
        if (!direction) {
            direction = 0
        }
        // this.viewer.entities.removeAll();
        // this.handler.destroy();
        this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas);
        this.handler.setInputAction((click) => {
            /**点击位置笛卡尔坐标 */
            let cartesian = this.viewer.camera.pickEllipsoid(click.position, this.viewer.scene.globe.ellipsoid);
            if (!cartesian) {
                // 如果点击位置不在地球上，直接返回
                return;
            }
            /**笛卡尔转弧度坐标 */
            let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic());
            /**点击位置经度 */
            let lng = Cesium.Math.toDegrees(cartographic.longitude);
            /**点击位置维度 */
            let lat = Cesium.Math.toDegrees(cartographic.latitude);
            /**实体的唯一标注 */
            let id = new Date().getTime();
            // let arrowEntity = this.viewer.entities.add({
            //     show: true,
            //     position: Cesium.Cartesian3.fromDegrees(lng, lat, 15.2),
            //     // id: id,
            //     ellipse: {
            //         semiMinorAxis: 32,
            //         semiMajorAxis: 32,
            //         material: new Cesium.ImageMaterialProperty({
            //             image: '/img/arrow1.png', // 图片以材质的方式填充
            //             // repeat: new Cesium.Cartesian2(1, 1)
            //         }),
            //         stRotation: direction, // Arrow direction in radians
            //     }
            // });

            let modelMatrix = Cesium.Transforms.headingPitchRollToFixedFrame(
                Cesium.Cartesian3.fromDegrees(lng, lat, 15.2),
                new Cesium.HeadingPitchRoll(0, 0, 0)
            );
            let arrowEntity = this.viewer.entities.add({
                position: Cesium.Cartesian3.fromDegrees(lng, lat, 15.2),
                id: id,
                model: {
                    uri: '/img/arrow.glb', // 你的箭头模型的路径
                    modelMatrix: modelMatrix,
                    color: Cesium.Color.RED, // 设置模型颜色为白色
                    scale: 1.0, // 初始大小
                    minimumPixelSize: 10,
                },
                label: { // 添加标签
                    text: name, // 文字内容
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
            // entity.model.color
            let hpr = new Cesium.HeadingPitchRoll(Cesium.Math.toRadians(direction), 0, 0);
            let orientation = Cesium.Transforms.headingPitchRollQuaternion(Cesium.Cartesian3.fromDegrees(lng, lat, 15.2), hpr);
            //   // 设置模型的朝向
            arrowEntity.orientation = orientation;
            this.infoDetail.point.push({ id: id, position: [lng, lat], direction: direction });
            // 销毁当前 handler
            this.handler.destroy();
            if (typeof this.drawCompleteCallback === 'function') {
                this.drawCompleteCallback(this.infoDetail, arrowEntity);
            }
        }, Cesium.ScreenSpaceEventType.LEFT_CLICK);

        this.handler.setInputAction((click) => {
            // 销毁当前 handler
            // this.handler.destroy();
        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK);
    }

    //绘制点数据
    drawPoint(name,length,pointName,actionData) {
        // this.viewer.entities.removeAll()
        // this.handler.destroy()
        this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas)
        this.handler.setInputAction((click) => {
            /**点击位置笛卡尔坐标 */
            let cartesian = this.viewer.camera.pickEllipsoid(click.position, this.viewer.scene.globe.ellipsoid)
            if (!cartesian) {
                // 如果点击位置不在地球上，那么直接返回
                return;
            }
            /**笛卡尔转弧度坐标 */
            let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic())
                /**点击位置经度 */
            let lng = Cesium.Math.toDegrees(cartographic.longitude)
                /**点击位置维度 */
            let lat = Cesium.Math.toDegrees(cartographic.latitude)
            let height = Cesium.Math.toDegrees(cartographic.height)
                /**实体的唯一标注 */
            let id 
            if(name){
                if(length && length != 'action'){
                    id = name + 'linePointEntity' + (length++)
                }else if(length == 'action'){
                    // 使用动作的唯一标识符生成唯一ID
                    if(actionData && actionData.axnKeyword) {
                        id = name + 'actionPoint_' + actionData.axnKeyword
                    } else {
                        id = name + 'actionPoint'
                    }
                }else{
                    id = name + 'linePointEntity0'
                }
            }else{
                id = new Date().getTime()
            }
            let pointEntity = this.viewer.entities.add({
                position: Cesium.Cartesian3.fromDegrees(lng, lat, height),
                name: 'agentKeyModel',
                id: id,
                point: {
                    pixelSize: 8,
                    color: Cesium.Color.BLUE,
                }
            })
            // 导入实例时会传递name（agentID），所以判断了只有存在name时会添加编号
            if(name){
                let num
                if(!length){
                    num = '1'
                }else{
                    if(pointName){
                        num = pointName
                    }else if(length == 'action' && actionData && actionData.axnNameI18n){
                        // 如果是动作点，显示动作名称
                        num = actionData.axnNameI18n
                    }else{
                        num = (length) + ''
                    }
                }
                // 添加标签显示编号
                let label = this.viewer.entities.add({
                    position: pointEntity.position.getValue(Cesium.JulianDate.now()),
                    name: 'agentKeyModel',
                    id: id + 'label',
                    label: {
                        text: num, // 使用索引作为编号
                        fillColor: Cesium.Color.WHITE,
                        backgroundColor: Cesium.Color.BLACK,
                        font: length == 'action' ? '18px sans-serif' : '24px sans-serif', // 动作点使用较小字体
                        style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                        outlineWidth: 2,
                        pixelOffset: new Cesium.Cartesian2(15, 0) // 调整标签位置
                    }
                });
                // 使用 CallbackProperty 动态更新标签位置
                label.position = new Cesium.CallbackProperty(() => {
                    return pointEntity.position.getValue(Cesium.JulianDate.now());
                }, false);
            }

            this.pointEntityId = id;
            this.infoDetail.point.push({ id: id, position: [lng, lat] })
                // 销毁当前 handler
            this.handler.destroy();
            if (typeof this.drawCompleteCallback === 'function') {
                this.drawCompleteCallback(this.infoDetail, pointEntity);
            }
        }, Cesium.ScreenSpaceEventType.LEFT_CLICK)

        this.handler.setInputAction((click) => {
            // 销毁当前 handler
            // this.handler.destroy();
        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK)
    }

    clearHandler() {
            if (this.handler) {
                this.handler.destroy();
                this.handler = null;
            }
        }
        /******* 
         * @function: function
         * @description: 绘制矩形区域
         * @return {*}
         * @author: xk
         */
    drawRectangle() {
        this.handler.destroy()
            /**
             * 矩形四点坐标
             */
        let westSouthEastNorth = []
            /**实体的唯一标注 */
        let id = null
            /**地图点击对象 */
        this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas)
        this.handler.setInputAction((click) => {
            /**点击位置笛卡尔坐标 */
            let cartesian = this.viewer.camera.pickEllipsoid(click.position, this.viewer.scene.globe.ellipsoid)
                /**笛卡尔转弧度坐标 */
            let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic())
                /**点击位置经度 */
            let lng1 = Cesium.Math.toDegrees(cartographic.longitude)
                /**点击位置维度 */
            let lat1 = Cesium.Math.toDegrees(cartographic.latitude)
                /**边框坐标 */
            westSouthEastNorth = [lng1, lat1]
            id = new Date().getTime()
            if (westSouthEastNorth) {
                this.handler.removeInputAction(Cesium.ScreenSpaceEventType.LEFT_CLICK)
            }
            /**面实例对象 */
            let polygons = this.viewer.entities.add({
                name: 'rectangle',
                id: id,
                polygon: {
                    hierarchy: new Cesium.CallbackProperty(function() {
                        return {
                            positions: Cesium.Cartesian3.fromDegreesArray(westSouthEastNorth)
                        }
                    }, false),
                    height: 0,
                    // 填充的颜色，withAlpha透明度
                    material: this.config.material,
                    // 是否被提供的材质填充
                    fill: true,
                    // 是否显示
                    show: true,
                },
                polyline: {
                    positions: new Cesium.CallbackProperty(function() { return Cesium.Cartesian3.fromDegreesArray(westSouthEastNorth) }, false),
                    material: this.config.borderColor,
                    width: this.config.borderWidth,
                    zIndex: 1
                }
            })
            this.rectangleEntity = polygons

            this.handler.setInputAction((move) => {
                let cartesian = this.viewer.camera.pickEllipsoid(move.endPosition, this.viewer.scene.globe.ellipsoid)
                let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic())
                let lng = Cesium.Math.toDegrees(cartographic.longitude)
                let lat = Cesium.Math.toDegrees(cartographic.latitude)

                westSouthEastNorth = [lng1, lat1, lng1, lat, lng, lat, lng, lat1, lng1, lat1]


            }, Cesium.ScreenSpaceEventType.MOUSE_MOVE)


        }, Cesium.ScreenSpaceEventType.LEFT_CLICK)


        this.handler.setInputAction((movement) => {

            const wrappedData = [];
            for (let i = 0; i < westSouthEastNorth.length; i += 2) {
                wrappedData.push([westSouthEastNorth[i], westSouthEastNorth[i + 1]]);
            }


            //回调父组件值
            this.infoDetail.rectangle.push({ id: id, position: wrappedData })

            this.handler.destroy();

            if (typeof this.drawCompleteCallback === 'function') {
                this.drawCompleteCallback(this.infoDetail, this.pointEntities, this.rectangleEntity);
            }


        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK)

    }

    /******* 
     * @function: function
     * @description: 绘制圆形区域
     * @return {*}
     * @author: xk
     */
    drawCircle() {
        this.handler.destroy()
            /**实体的唯一标注 */
        let id = null

        /**圆半径 */
        let radius = 0
            /**圆心 */
        let lngLat = []
            /**鼠标事件 */
        this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas)
        this.handler.setInputAction((click) => {
            id = new Date().getTime()
            let cartesian = this.viewer.camera.pickEllipsoid(click.position, this.viewer.scene.globe.ellipsoid)
            let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic())
            let lng = Cesium.Math.toDegrees(cartographic.longitude)
            let lat = Cesium.Math.toDegrees(cartographic.latitude)
            lngLat = [lng, lat]
            let entity = this.viewer.entities.add({
                position: new Cesium.CallbackProperty(function() { return new Cesium.Cartesian3.fromDegrees(...lngLat, 0) }, false),
                name: 'circle',
                id: id,
                ellipse: {
                    height: 0,
                    outline: true,
                    material: this.config.material,
                    outlineColor: this.config.borderColor,
                    outlineWidth: this.config.borderWidth
                }
            })

            entity.ellipse.semiMajorAxis = new Cesium.CallbackProperty(function() { return radius }, false)
            entity.ellipse.semiMinorAxis = new Cesium.CallbackProperty(function() { return radius }, false)

            if (lngLat) {
                this.handler.removeInputAction(Cesium.ScreenSpaceEventType.LEFT_CLICK)
            }

            this.handler.setInputAction((move) => {
                let cartesian2 = this.viewer.camera.pickEllipsoid(move.endPosition, this.viewer.scene.globe.ellipsoid)
                radius = Cesium.Cartesian3.distance(cartesian, cartesian2)
            }, Cesium.ScreenSpaceEventType.MOUSE_MOVE)

            this.circleEntity = entity

        }, Cesium.ScreenSpaceEventType.LEFT_CLICK)

        this.handler.setInputAction((movement) => {

            let ellipse = new Cesium.EllipseGeometry({
                center: Cesium.Cartesian3.fromDegrees(lngLat[0], lngLat[1]),
                semiMinorAxis: radius,
                semiMajorAxis: radius
            });

            // 创建一个椭圆几何体的实例
            let ellipseGeometry = Cesium.EllipseGeometry.createGeometry(ellipse);

            // 获取轮廓坐标点
            let positions = ellipseGeometry.attributes.position.values;

            // 将轮廓坐标点转换为经纬度坐标
            let outlineCoordinates = [];
            for (let i = 0; i < positions.length; i += 3) {
                let position = new Cesium.Cartesian3(positions[i], positions[i + 1], positions[i + 2]);
                let cartographic = Cesium.Cartographic.fromCartesian(position);
                let longitude = Cesium.Math.toDegrees(cartographic.longitude);
                let latitude = Cesium.Math.toDegrees(cartographic.latitude);
                outlineCoordinates.push([longitude, latitude]);
            }

            this.infoDetail.circle.push({ id: id, position: outlineCoordinates })

            this.handler.destroy();



            if (typeof this.drawCompleteCallback === 'function') {
                this.drawCompleteCallback(this.infoDetail, this.pointEntities, this.circleEntity);
            }

        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK)


    }

    /******* 
     * @function: function
     * @description: 自定义区域绘制
     * @return {*}
     * @author: xk
     */
    drawPlane() {
        this.clearHandler()
        // 移除所有实体的操作会导致之前的绘制丢失，应该只移除当前Draw实例相关的或者不移除
        // this.viewer.entities.removeAll() 
            /**实体的唯一标注 */
        let id = new Date().getTime()
            /**记录拐点坐标 */
        let positions = [],
            /**记录返回结果 */
            codeInfo = [],
            /**面的hierarchy属性 */
            polygon = new Cesium.PolygonHierarchy(),
            _polygonEntity = new Cesium.Entity(),
            /**面对象配置 */
            polyObj = null
        this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas);
        // left
        this.handler.setInputAction((movement) => {
            let cartesian = this.viewer.camera.pickEllipsoid(movement.position, this.viewer.scene.globe.ellipsoid);
            let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic())
            let lng = Cesium.Math.toDegrees(cartographic.longitude)
            let lat = Cesium.Math.toDegrees(cartographic.latitude)


            if (cartesian && cartesian.x) {
                if (positions.length == 0) {
                    positions.push(cartesian.clone());
                }
                codeInfo.push([lng, lat])
                positions.push(cartesian.clone());
                polygon.positions.push(cartesian.clone())
                if (!polyObj) {
                    _polygonEntity.polyline = {
                        width: this.config.borderWidth,
                        material: this.config.borderColor,
                        clampToGround: false
                    }
                    _polygonEntity.polyline.positions = new Cesium.CallbackProperty(function() {
                        return positions
                    }, false)

                    _polygonEntity.polygon = {

                        hierarchy: new Cesium.CallbackProperty(function() {
                            return polygon
                        }, false),

                        material: this.config.material,
                        clampToGround: false
                    }
                    _polygonEntity.name = 'polygon'

                    _polygonEntity._id = id
                    polyObj = this.viewer.entities.add(_polygonEntity)
                }

            }
            this.polygonEntity = polyObj

        }, Cesium.ScreenSpaceEventType.LEFT_CLICK);
        // mouse
        this.handler.setInputAction((movement) => {
            let cartesian = this.viewer.camera.pickEllipsoid(movement.endPosition, this.viewer.scene.globe.ellipsoid);
            let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic())
            let lng = Cesium.Math.toDegrees(cartographic.longitude)
            let lat = Cesium.Math.toDegrees(cartographic.latitude)

            if (positions.length >= 0) {
                if (cartesian && cartesian.x) {
                    positions.pop()
                    positions.push(cartesian);
                    polygon.positions.pop()
                    polygon.positions.push(cartesian);
                    codeInfo.pop()
                    codeInfo.push([lng, lat]);
                }
            }
        }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);

        // right
        this.handler.setInputAction((movement) => {
            // 去掉鼠标移动时产生的“临时点”，并闭合多边形边界
            // MOUSE_MOVE 会持续把最后一个点更新为当前鼠标位置
            // 右键完成时需要移除这个临时点，否则会导致点数和边数不匹配
            if (codeInfo.length > 0) {
                codeInfo.pop()
            }
            if (positions.length > 0) {
                positions.pop()
            }
            if (polygon.positions.length > 0) {
                polygon.positions.pop()
            }

            // 闭合 polyline：把第一个点追加到末尾，确保最后一段边显示出来
            if (positions.length >= 2) {
                positions.push(positions[0])
            }

            this.pointEntities = []
            for (let index = 0; index < codeInfo.length; index++) {
                const element = codeInfo[index];
                let point
                    // 添加点 Entity 将其可视化出来
                point = this.viewer.entities.add({
                    position: Cesium.Cartesian3.fromDegrees(element[0], element[1]),
                    point: {
                        pixelSize: 8,
                        color: Cesium.Color.BLUE,
                    }
                });
                this.pointEntities.push(point)
            }

            this.infoDetail.planeSelf.push({ id: id, positions: codeInfo })

            this.handler.destroy();
            if (typeof this.drawCompleteCallback === 'function') {
                this.drawCompleteCallback(this.infoDetail, this.pointEntities, this.polygonEntity);
            }


        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK);

    }

    /******* 
     * @function: function
     * @return {*}
     * @author: xk
     * @description: 绘制线段
     */
    drawLine(name) {
        let defaultHeight = 500;
        let id = null;
        let positions = [];
        let codeInfo = [];
        let polygon = new Cesium.PolygonHierarchy();
        let _polygonEntity = new Cesium.Entity();
        let polyObj = null;
        this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas);
        this.handler.setInputAction((movement) => {
            id = new Date().getTime();
            let cartesian = this.viewer.camera.pickEllipsoid(movement.position, this.viewer.scene.globe.ellipsoid);
            if (Cesium.defined(cartesian)) {
                let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic());
                let lng = Cesium.Math.toDegrees(cartographic.longitude);
                let lat = Cesium.Math.toDegrees(cartographic.latitude);
                let height = Cesium.Math.toDegrees(cartographic.height);
                // let height = 200;

                if (positions.length === 0) {
                    positions.push(cartesian.clone());
                    positions.push(cartesian.clone());
                    codeInfo.push([lng, lat, height]);
                    codeInfo.push([lng, lat, height]);
                } else {
                    positions.splice(positions.length - 1, 0, cartesian.clone());
                    codeInfo.splice(codeInfo.length - 1, 0, [lng, lat, height]);
                    positions[positions.length - 1] = cartesian.clone();
                    codeInfo[codeInfo.length - 1] = [lng, lat, height];
                }

                if (!polyObj) {
                    _polygonEntity.polyline = {
                        width: 2,
                        material: this.config.borderColor,
                        clampToGround: false,
                        positions: new Cesium.CallbackProperty(function() {
                            return positions;
                        }, false),
                    };
                    _polygonEntity.name = 'lineEntity';
                    _polygonEntity._id = id;
                    polyObj = this.viewer.entities.add(_polygonEntity);
                }
            }
            this.lineEntity = polyObj;
        }, Cesium.ScreenSpaceEventType.LEFT_CLICK);

        this.handler.setInputAction((movement) => {
            let cartesian = this.viewer.camera.pickEllipsoid(movement.endPosition, this.viewer.scene.globe.ellipsoid);

            if (Cesium.defined(cartesian) && positions.length >= 2) { // 检查 cartesion 是否有效
                let cartographic = Cesium.Cartographic.fromCartesian(cartesian, this.viewer.scene.globe.ellipsoid, new Cesium.Cartographic());
                let lng = Cesium.Math.toDegrees(cartographic.longitude);
                let lat = Cesium.Math.toDegrees(cartographic.latitude);
                let height = Cesium.Math.toDegrees(cartographic.height);
                // let height = 200
                positions[positions.length - 1] = cartesian.clone();
                codeInfo[codeInfo.length - 1] = [lng, lat, height];
            }
        }, Cesium.ScreenSpaceEventType.MOUSE_MOVE);

        this.handler.setInputAction((movement) => {
            const finalCodeInfo = codeInfo.slice(0, Math.max(0, codeInfo.length - 1));
            if (finalCodeInfo.length < 2) {
                try {
                    if (polyObj) {
                        this.viewer.entities.remove(polyObj);
                    }
                } catch (e) {}
                this.handler.destroy();
                return;
            }

            this.pointEntities = [];

            for (let index = 0; index < finalCodeInfo.length; index++) {
                const element = finalCodeInfo[index];
                let point
                let pointId = ''
                if(name){

                    pointId = name + 'linePointEntity' + index
                        // 添加点 Entity 将其可视化出来
                    point = this.viewer.entities.add({
                        position: Cesium.Cartesian3.fromDegrees(element[0], element[1], element[2]),
                        name: 'agentKeyModel',
                        id: pointId,
                        point: {
                            pixelSize: 8,
                            color: Cesium.Color.BLUE,
                        }
                    });
                }else{
                        // 添加点 Entity 将其可视化出来
                    point = this.viewer.entities.add({
                        position: Cesium.Cartesian3.fromDegrees(element[0], element[1], element[2]),
                        name: 'agentKeyModel',
                        point: {
                            pixelSize: 8,
                            color: Cesium.Color.BLUE,
                        }
                    });
                }
                //如果name存在则label的id为name + 'linePointEntity' + index + 'label'
                let label
                if(name){
                    // 添加标签显示编号
                    label = this.viewer.entities.add({
                        position: point.position.getValue(Cesium.JulianDate.now()),
                        name: 'agentKeyModel',
                        id: name + 'linePointEntity' + index + 'label',
                        label: {
                            text: (index + 1).toString(), // 使用索引作为编号
                            fillColor: Cesium.Color.WHITE,
                            backgroundColor: Cesium.Color.BLACK,
                            font: '24px sans-serif',
                            style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                            outlineWidth: 2,
                            pixelOffset: new Cesium.Cartesian2(15, 0) // 调整标签位置
                        }
                    });
                }else{
                    label = this.viewer.entities.add({
                        position: point.position.getValue(Cesium.JulianDate.now()),
                        name: 'agentKeyModel',
                        label: {
                            text: (index + 1).toString(), // 使用索引作为编号
                            fillColor: Cesium.Color.WHITE,
                            backgroundColor: Cesium.Color.BLACK,
                            font: '24px sans-serif',
                            style: Cesium.LabelStyle.FILL_AND_OUTLINE,
                            outlineWidth: 2,
                            pixelOffset: new Cesium.Cartesian2(15, 0) // 调整标签位置
                        }
                    });
                }
                // 使用 CallbackProperty 动态更新标签位置
                label.position = new Cesium.CallbackProperty(() => {
                    return point.position.getValue(Cesium.JulianDate.now());
                }, false);
                this.pointEntities.push(point)
            }
            //如果name存在则线的id为name + 'lineEntity'，否则为时间戳
            // 创建 Polyline 实体
            let polylineEntity = this.viewer.entities.add({
                name: 'agentKeyModel',
                id: name ? name + 'lineEntity' : id,
                polyline: {
                    positions: new Cesium.CallbackProperty(() => {
                        return this.pointEntities.map(point => point.position.getValue(Cesium.JulianDate.now()));
                    }, false),
                    width: 2,
                    material: this.config.borderColor,
                    clampToGround: false,
                }
            });
            polyObj.show = false
            // this.pointEntities.push(lastPoint)
            this.infoDetail.line.push({ id: polylineEntity.id, positions: finalCodeInfo });
            this.handler.destroy();

            if (typeof this.drawCompleteCallback === 'function') {
                this.drawCompleteCallback(this.infoDetail, this.pointEntities, polylineEntity);
            }
        }, Cesium.ScreenSpaceEventType.RIGHT_CLICK);
    }

    /******* 
     * @function: function
     * @description: 移除实体对象
     * @return {*}
     * @author: xk
     */
    removeEntity() {
            this.handler = new Cesium.ScreenSpaceEventHandler(this.viewer.scene.canvas)
            this.handler.setInputAction((move) => {
                /**实体对象信息  {id：entities，primitive：。。} */
                let pick = this.viewer.scene.pick(move.endPosition);

                if (pick && pick.id && pick.id.id) {
                    document.body.style.cursor = "pointer";
                    this.handler.setInputAction((click) => {
                        let newPoint
                        switch (pick.id.name) {

                            case 'point':
                                /**删除某一条数据 */
                                newPoint = this.infoDetail.point.filter(item => item.id != pick.id._id)
                                this.infoDetail.point = newPoint
                                break
                            case 'line':
                                /**删除某一条数据 */
                                newPoint = this.infoDetail.line.filter(item => item.id != pick.id._id)
                                this.infoDetail.line = newPoint
                                break
                            case 'rectangle':
                                /**删除某一条数据 */
                                newPoint = this.infoDetail.rectangle.filter(item => item.id != pick.id._id)
                                this.infoDetail.rectangle = newPoint
                                break

                            case 'planeSelf':
                                /**删除某一条数据 */
                                newPoint = this.infoDetail.planeSelf.filter(item => item.id != pick.id._id)
                                this.infoDetail.planeSelf = newPoint
                                break
                            case 'circle':
                                /**删除某一条数据 */
                                newPoint = this.infoDetail.circle.filter(item => item.id != pick.id._id)
                                this.infoDetail.circle = newPoint
                                break
                            default:
                                break
                        }
                        this.handler.destroy();
                        this.viewer.entities.remove(pick.id)
                    }, Cesium.ScreenSpaceEventType.LEFT_CLICK)

                } else {
                    document.body.style = "cursor: default;";
                }
            }, Cesium.ScreenSpaceEventType.MOUSE_MOVE)
        }
        /******* 
         * @function: function
         * @return {*}
         * @author: xk
         * @description: 返回绘制数据
         */
    backInfoDetail() {
        return this.infoDetail
    }

}
