#include "scriptfunx_smd_field_tmpl_create.h"
#include "ScriptDefines.h"
#include "InstFieldMedia.h"
#include "InstSensingMedia.h"
#include "InstagentCommon.h"

#include "GengineCommon.h"

#include "easy/profiler.h"

double iagnt::scriptfunx_smd_field_tmpl_create::operator()(std::string& result,
                                                   parameter_list_t parameters)
{
    EASY_FUNCTION(profiler::colors::SkyBlue)

    if (parameters.size() < 7) return 0;

    def_sfx_extract_integer;
    def_sfx_extract_qstring;
    const auto agentidstr   = sfx_extract_qstring(0);
    const auto fldkey   = sfx_extract_qstring(1);
    const auto tmplmodsig   = sfx_extract_qstring(2);
    const auto modsig   = sfx_extract_qstring(3);
    const auto wkmd    = sfx_extract_integer(4);
    const auto newwkmd    = wkmd;
    generic_type& errorgt   = parameters[5];
    const auto dbgcode = sfx_extract_integer(6);

    auto agent = sfx_get_agent;

    if (!agent) {
        double td = 1;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto tolonglongok = false;
    auto modsigll = modsig.toULongLong(&tolonglongok);
    if (!tolonglongok) {
        double td = 17;
        memcpy(errorgt.data, &td, sizeof(td));
        return 0;
    }

    auto smd = agent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldkey,tmplmodsig, modsigll);
    if (nullptr == smd)
    {
        smd = agent->sensingmedia_or_null_by_fieldkey_tmplsig_associationmodsig(fldkey,tmplmodsig,agentidstr.toULongLong(),  modsigll);
    }

    auto update_smd_workingmode=[&](ifldmd::InstSensingMedia * smdnew)
    {
        if(smdnew && smdnew->workingmode() != static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newwkmd))
        {
            smdnew->set_valid(true);
            smdnew->set_workingmode(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newwkmd));
            smdnew->workingmode_update_immediately();
        }
    };
    //检查指定工作模式的smd是否存在
    if(smd && smd->fieldmedia()->key() == fldkey && smd->tmpl_modulation_sig() == tmplmodsig.toULongLong())
    {   //存在
        //无效
        if(!smd->is_valid())
        {
            //如果是休眠状态，则启动复用
            if(smd->workingmode() == ifldmd::FMD_WKMD____SLEEP___)
            {
                smd->reuse(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd),static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(newwkmd),"");
                modsigll = smd->modulation_sig();
                if (dbgcode == 2)
                {
                    std::stringstream ss;
                    ss<< "scriptfunx_smd_field_tmpl_create update exist " <<" fldmd id "<< fldkey.toStdString()<<" modsigll id "<< modsigll<<" usage_type "<<(uint32_t)smd->usage_type()<<"\n";
                    std::cout<<ss.str();
                }
            }
            else
            {
                //更新新的工作模式
                update_smd_workingmode(smd);
                modsigll = smd->modulation_sig();
            }
        }
        else
        {
            //有效
            //更新新的工作模式
            update_smd_workingmode(smd);
            modsigll = smd->modulation_sig();
        }

        if (dbgcode == 2)
        {
            std::stringstream ss;
            ss<< "scriptfunx_smd_field_tmpl_create exist " <<" fldkwd "<<fldkey.toStdString()<<" modsigll id "<< modsigll<<" usage_type "<<(uint32_t)smd->usage_type()<<"\n";
            std::cout<<ss.str();
        }
    }
    else
    {
        ifldmd::InstFieldMedia * fldmd = agent->fieldmedia_or_null_by_fieldkey(fldkey);
        if (!fldmd)
        {
            double td = 16;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }

        bool ok = false;
        ifldmd::SensingMediaIdType smdid_alloc = (agent->sensingmedia_or_null(modsigll) != nullptr) ? gng::GengineCommon::generate_random_positive_uint64() : modsigll;
        auto smdid = fldmd->create_sensingmedia(static_cast<ifldmd::InstFieldMediaSensingMediaWorkingMode>(wkmd),
                                   "",
                                   smdid_alloc,
                                   0,
                                   ok);



        if (!ok)
        {
            double td = 18;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }
        //更新新的工作模式
        auto smdnew = agent->sensingmedia_or_null_by_fieldkey_tmplsig_modsig(fldkey,tmplmodsig, smdid);
        if(smdnew )
        {
            if(smdid_alloc != modsigll)
            {
                smdnew->append_modsig_association(agentidstr.toULongLong(), modsigll);
                modsigll = smdid_alloc;
            }
            update_smd_workingmode(smdnew);
        }
        else
        {
            double td = 18;
            memcpy(errorgt.data, &td, sizeof(td));
            return 0;
        }

        if (dbgcode == 2)
        {
            std::stringstream ss;
            ss<< "scriptfunx_smd_field_tmpl_create create" <<" fldkey "<<fldkey.toStdString()<<" modsigll id "<< modsigll<<" usage_type "<<(uint32_t)smdnew->usage_type()<<"\n";
            std::cout<<ss.str();
        }
    }

    result = QString::number(modsigll).toStdString();

    // err return
    double td = 0;
    memcpy(errorgt.data, &td, sizeof(td));

    return 0;

}
