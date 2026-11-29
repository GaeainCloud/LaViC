#include "cgntviff_prejudgment.h"
#include "GaeaComm.h"

#include "httpclientinstance.h"
#include "./proto/protoc/AgentPositionInfo.pb.h"
#include "gaeactor_transmit_define.h"

cgntviff_prejudgment::cgntviff_prejudgment(QObject *parent)
    : cgntv::CognitiveIFFBase(parent)
{
    load_config_from_json(this->plugin_name());
    load_evidences();


}

cgntviff_prejudgment::~cgntviff_prejudgment()
{
}

cgntv::CognitiveIFFBase *cgntviff_prejudgment::create_plugin(QObject *parent)
{
    cgntviff_prejudgment* t(new cgntviff_prejudgment(parent));
    return t;
}

cgntv::CognitiveIFFResultType cgntviff_prejudgment::assess_iff_result(const quint64 &agent_a_id,
                                                                      const QString& target_fusion_id,
                                                                      QStringList &evidences_in_support,
                                                                      QStringList &evidences_against,
                                                                      QStringList &assumptions)
{
    static int packindex = 0;
    int headsize = gaeacomm::ConnectionRedis::get_tgtfsn_id_().size();
    auto targethandinglist = target_fusion_id.mid(headsize, target_fusion_id.size() - headsize).split("_");
    auto target_index = targethandinglist.at(0).toULongLong();
    auto handlekey = targethandinglist.at(1).toULongLong();
    auto location = gaeacomm::GaeaComm::getInstance().conn_channel().get_target_handling_id_location(target_index, handlekey);
    QString iffcodestr;
    auto iffcode = gaeacomm::GaeaComm::getInstance().conn_channel().get_agent_iffcode(target_index);
    if(iffcode.has_value())
    {
        iffcodestr = QString::fromStdString(iffcode.value());
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    //更新目标间的跟踪关系
//    std::unordered_map<UINT64, bool> get_target_handling_followagent(const UINT64 & agentbid, const std::string& agent_iffcode, const UINT64 &targetindex);
    std::optional<std::unordered_map<UINT64, bool>> followaagents = gaeacomm::GaeaComm::getInstance().conn_channel().get_target_handling_followagent(target_index, handlekey);

    if(followaagents.has_value())
    {
        auto itor = followaagents.value().begin();
        while(itor != followaagents.value().end())
        {
            if(itor->second)
            {
                if(m_followagentinfo.find(itor->first) == m_followagentinfo.end())
                {

                    m_followagentinfo.insert(std::pair(itor->first, target_fusion_id));
                }
            }
            itor++;
        }
    }
    ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
    auto generateRandomNumber=[]()->int {
        // 创建随机数生成器
        std::random_device rd;
        std::mt19937 gen(rd());

        // 创建一个在0到255之间的均匀分布
        std::uniform_int_distribution<> dis(0, 255);

        // 生成随机数
        return dis(gen);
    };

    if(location.has_value() && m_sendata_callback && fabs(location.value().speed - 0.0) > EPSILON_7 && fabs(location.value().azimuth-0.0) > EPSILON_7)
    {
        QJsonObject requestobj;
        QJsonObject request;
        request.insert("obsvdLongitude",location.value().rt_target_lon_);
        request.insert("obsvdLatitude",location.value().rt_target_lat_);
        request.insert("obsvdHeight",location.value().rt_target_hgt_);
        request.insert("rt_target_ref_",location.value().rt_target_ref_);
        request.insert("rt_target_sim_timestamp",location.value().rt_target_sim_timestamp);
        request.insert("speed",location.value().speed);
        request.insert("roll",location.value().roll);
        request.insert("pitch",location.value().pitch);
        request.insert("azimuth",location.value().azimuth);
        request.insert("bvalid_",location.value().bvalid_);

        double      follow_target_rt_target_lon_ = 0.0;
        double      follow_target_rt_target_lat_ = 0.0;
        double      follow_target_rt_target_hgt_ = 0.0;
        int         follow_target_rt_target_ref_ = 0.0;
        double      follow_target_rt_target_sim_timestamp = 0.0;
        double      follow_target_speed = 0.0;
        double      follow_target_roll = 0.0;
        double      follow_target_pitch = 0.0;
        double      follow_target_azimuth = 0.0;
        bool        follow_target_bvalid_ = false;

        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        //获取拦截 跟踪目标 数据
        if(m_followagentinfo.find(target_index) != m_followagentinfo.end())
        {
            QString follow_target_fusion_id = m_followagentinfo.at(target_index);

            auto follow_targethandinglist = follow_target_fusion_id.mid(headsize, follow_target_fusion_id.size() - headsize).split("_");
            auto follow_target_index = follow_targethandinglist.at(0).toULongLong();
            auto follow_handlekey = follow_targethandinglist.at(1).toULongLong();

            auto follow_location = gaeacomm::GaeaComm::getInstance().conn_channel().get_target_handling_id_location(follow_target_index, follow_handlekey);

            if(follow_location.has_value())
            {
                follow_target_rt_target_lon_ = follow_location.value().rt_target_lon_;
                follow_target_rt_target_lat_ = follow_location.value().rt_target_lat_;
                follow_target_rt_target_hgt_ = follow_location.value().rt_target_hgt_;
                follow_target_rt_target_ref_ = follow_location.value().rt_target_ref_;
                follow_target_rt_target_sim_timestamp = follow_location.value().rt_target_sim_timestamp;
                follow_target_speed = follow_location.value().speed;
                follow_target_roll = follow_location.value().roll;
                follow_target_pitch = follow_location.value().pitch;
                follow_target_azimuth = follow_location.value().azimuth;
                follow_target_bvalid_ = follow_location.value().bvalid_;
            }
        }

        request.insert("target_obsvdLongitude",follow_target_rt_target_lon_);
        request.insert("target_obsvdLatitude",follow_target_rt_target_lat_);
        request.insert("target_obsvdHeight",follow_target_rt_target_hgt_);
        request.insert("target_rt_target_ref_",follow_target_rt_target_ref_);
        request.insert("target_rt_target_sim_timestamp",follow_target_rt_target_sim_timestamp);
        request.insert("target_speed",follow_target_speed);
        request.insert("target_roll",follow_target_roll);
        request.insert("target_pitch",follow_target_pitch);
        request.insert("target_azimuth",follow_target_azimuth);
        request.insert("target_bvalid_",follow_target_bvalid_);

        ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
        requestobj.insert("request",request);

        auto itor = m_prejudgment_model_url.begin();
        while(itor != m_prejudgment_model_url.end())
        {
            auto modelName = itor->first;
            auto modelHttpurl = std::get<0>(itor->second);
            auto filter = std::get<2>(itor->second);
            auto filtertype = std::get<3>(itor->second);

            bool bDeal = true;
            if(!filter.isEmpty())
            {
                if(filtertype == "skip")
                {
                    if(filter == iffcodestr)
                    {
                        bDeal = false;
                    }
                }
                if(filtertype == "unskip")
                {
                    if(filter != iffcodestr)
                    {
                        bDeal = false;
                    }
                }
            }
            if(!bDeal)
            {
                itor++;
                continue;
            }


            requestobj.insert("targethandle",target_fusion_id);
            requestobj.insert("voucher",packindex);
            requestobj.insert("messagecode","prejudgment");

            auto requesetstr = aos::AosKernelCommon::json_object_to_string(requestobj);
            std::string response;
            bool res = HttpClientInstance::getInstance().httpPost(modelHttpurl.toStdString().c_str(), requesetstr.toStdString(), response, 3);
            QJsonObject jsobj;
            if (res)
            {
                auto jstmp = QString::fromStdString(response);
                jsobj = aos::AosKernelCommon::string_to_json_object(jstmp);

            }
            else
            {
                QString jstmp ="{\"statusCode\" : 0,     \"message\" : \"\",     \"voucher\" : 7788235,     \"timestamp\" : 1728563703,     \"predictedWaypath\" : {       \"type\": \"FeatureCollection\",       \"features\": [         {           \"type\": \"Feature\",           \"properties\": {},           \"geometry\": {             \"coordinates\": [               [                 113.4430005451261,                 23.216670171934965,                 22.5               ],               [                 113.42381651809762,                 23.202451255957186,                 22.5               ],               [                 113.40664371970968,                 23.184959914749683,                 22.5               ],               [                 113.40107416347564,                 23.165332760530106,                 22.5               ],               [                 113.39442163797219,                 23.139585537357107,                 22.5               ]             ],             \"type\": \"LineString\"           }         }       ]     } }";
                jsobj = aos::AosKernelCommon::string_to_json_object(jstmp);

//                std::cout<<" cgntviff_prejudgment  call agentid: "<<agent_a_id <<" targetid "<<target_fusion_id.toStdString()<<" "<<m_prejudgment_model_url.size();
//                std::cout<<"test http call: "<<" url "<<modelHttpurl.toStdString()<<" request "<<requesetstr.toStdString();
//                qDebug()<<" response "<<jsobj<<" \n";
            }

            if(jsobj.contains("predictedWaypath") && jsobj.value("predictedWaypath").isObject())
            {
                auto predictedWaypath = jsobj.value("predictedWaypath").toObject();
                auto features  = predictedWaypath.value("features").toArray();
                if(!features.isEmpty())
                {
                    for(auto featuresitem :features)
                    {
                        auto featuresitemobj = featuresitem.toObject();

                        auto geometry = featuresitemobj.value("geometry").toObject();
                        auto coordinates = geometry.value("coordinates").toArray();
                        if(!coordinates.isEmpty())
                        {

                            ::msg::AgentPositionInfo::msg_transprejusdgmentline _transprejusdgmentline;
                            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                            _transprejusdgmentline.set_targetindex(targethandinglist.at(0).toStdString());
                            _transprejusdgmentline.set_handlekey(targethandinglist.at(1).toStdString());
                            _transprejusdgmentline.set_modelname(modelName.toStdString());
                            _transprejusdgmentline.set_total_index(packindex);
                            _transprejusdgmentline.set_series_index(std::get<1>(itor->second));
                            int cl_r = generateRandomNumber();
                            int cl_g = generateRandomNumber();
                            int cl_b = generateRandomNumber();
                            _transprejusdgmentline.set_cl_r(cl_r);
                            _transprejusdgmentline.set_cl_g(cl_g);
                            _transprejusdgmentline.set_cl_b(cl_b);
                            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////

                            ::msg::AgentPositionInfo::msg_TYPE_POLYGON_PT _TYPE_POLYGON_PT;
                            _TYPE_POLYGON_PT.set_param_longitude(location.value().rt_target_lon_);
                            _TYPE_POLYGON_PT.set_param_latitude(location.value().rt_target_lat_);
                            _TYPE_POLYGON_PT.set_param_amsl(location.value().rt_target_hgt_);
                            _TYPE_POLYGON_PT.set_param_ref(location.value().rt_target_ref_);
                            *_transprejusdgmentline.mutable_srclocation() = _TYPE_POLYGON_PT;
                            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//                            std::cout<<"response succeed http call: "<<" url "<<modelHttpurl.toStdString()/*<<" request "<<requesetstr.toStdString()*/<<" response "<<coordinates.size()<<"\n";

                            for(int index = 0; index < coordinates.size(); index++)
                            {
                                auto pt = coordinates.at(index).toArray();
                                if(pt.size() == 3)
                                {
                                    ::msg::AgentPositionInfo::msg_TYPE_POLYGON_PT polygonlist_item;
                                    polygonlist_item.set_param_longitude(pt[0].toDouble());
                                    polygonlist_item.set_param_latitude(pt[1].toDouble());
                                    polygonlist_item.set_param_amsl(pt[2].toDouble());
                                    polygonlist_item.set_param_ref(0);
                                    *_transprejusdgmentline.add_prejudmentline() = polygonlist_item;
                                }
                            }

                            E_CHANNEL_TRANSMITDATA_TYPE datatype = E_CHANNEL_TRANSMITDATA_TYPE_PREJUSTMENTLINE;
                            uint32_t irecvlen = _transprejusdgmentline.ByteSizeLong();
                            QByteArray by;
                            by.resize(sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t) + irecvlen);
                            memcpy(by.data(), &datatype, sizeof(E_CHANNEL_TRANSMITDATA_TYPE));
                            memcpy(by.data() + sizeof(E_CHANNEL_TRANSMITDATA_TYPE), &irecvlen, sizeof(uint32_t));
                            ///////////////////////////////////////////////////////////////////////////////////////////////////////////////////
                            BYTE * data = (BYTE *)(by.data()+sizeof(E_CHANNEL_TRANSMITDATA_TYPE) + sizeof(uint32_t));
                            _transprejusdgmentline.SerializeToArray(data, irecvlen);

                            m_sendata_callback((const BYTE *)by.data(),by.size());
                        }
                        else
                        {
//                            std::cout<<"error response failed http call: "<<" url "<<modelHttpurl.toStdString()<<" response coordinates is empty \n";
                        }
                    }
                }
                else
                {
//                    std::cout<<"error response failed http call: "<<" url "<<modelHttpurl.toStdString()<<" response features is empty \n";
                }
            }
            else
            {
//                std::cout<<"error response failed http call: "<<" url "<<modelHttpurl.toStdString()<<" response jsobj in invalid \n";
            }

            packindex++;
            std::get<1>(itor->second)++;
            itor++;
        }
    }
    return cgntv::CognitiveIFF_UNKNOWN;
}

void cgntviff_prejudgment::initialize()
{
    auto c_gntvKeyword = getCgntvKeyword();

    auto deal_setting_json=[&](const QJsonArray &prejudgmentModels)
    {
        for(auto item:prejudgmentModels)
        {
            auto itemobj = item.toObject();
            if(itemobj.contains("modelName") && itemobj.contains("modelHttpurl"))
            {
                auto modelName = itemobj.value("modelName").toString();
                auto modelHttpurl = itemobj.value("modelHttpurl").toString();
                auto filter = itemobj.value("filtercode").toString("");
                auto filtertype = itemobj.value("filterType").toString("");
                auto itor = m_prejudgment_model_url.find(modelName);
                if(itor == m_prejudgment_model_url.end())
                {
                    m_prejudgment_model_url.insert(std::make_pair(modelName, std::make_tuple(modelHttpurl,0,filter,filtertype)));
                }
            }
        }
    };

    if(c_gntvKeyword.isEmpty())
    {
        auto defaultSettingsJo_tmp = getDefaultSettingsJo();
        if(defaultSettingsJo_tmp.contains("prejudgmentModels") && defaultSettingsJo_tmp.value("prejudgmentModels").isArray())
        {
            auto prejudgmentModels = defaultSettingsJo_tmp.value("prejudgmentModels").toArray();
            deal_setting_json(prejudgmentModels);
        }
    }
    else
    {

        if(c_gntvKeyword.contains("prejudgmentModels") && c_gntvKeyword.value("prejudgmentModels").isArray())
        {
            auto prejudgmentModels = c_gntvKeyword.value("prejudgmentModels").toArray();
            deal_setting_json(prejudgmentModels);
        }
    }

    {

        auto itor = m_prejudgment_model_url.begin();
        while(itor != m_prejudgment_model_url.end())
        {
            auto modelName = itor->first;
            auto modelHttpurl = std::get<0>(itor->second);
            auto filter = std::get<2>(itor->second);
            auto filtertype = std::get<3>(itor->second);

            QJsonObject requestobj;
            requestobj.insert("targethandle","");
            requestobj.insert("voucher",0);
            requestobj.insert("messagecode","reset");

            auto requesetstr = aos::AosKernelCommon::json_object_to_string(requestobj);
            std::string response;
            HttpClientInstance::getInstance().httpPost(modelHttpurl.toStdString().c_str(), requesetstr.toStdString(), response, 3);
            itor++;
        }
    }
}

void cgntviff_prejudgment::finalize()
{

}

QString cgntviff_prejudgment::plugin_name()
{
    return native_plugin_name_;
}
