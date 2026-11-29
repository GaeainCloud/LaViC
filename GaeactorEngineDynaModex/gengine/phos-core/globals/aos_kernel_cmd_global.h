#ifndef AOS_KERNEL_CMD_GLOBAL_H
#define AOS_KERNEL_CMD_GLOBAL_H

#include <QMap>
#include "aos_kernel_global_base.h"
namespace aos {

DECLARE_CONSTANT_QSTRING(cmd_name_call , "call")
DECLARE_CONSTANT_QSTRING(cmd_name_shm , "shm")
DECLARE_CONSTANT_QSTRING(cmd_name_cfgfnwk , "cfgfnwk")
DECLARE_CONSTANT_QSTRING(cmd_name_chkmssn , "chkmssn")
DECLARE_CONSTANT_QSTRING(cmd_name_cmprmssn , "cmprmssn")
DECLARE_CONSTANT_QSTRING(cmd_name_cpsgr , "cpsgr")
DECLARE_CONSTANT_QSTRING(cmd_name_cpsgr_precheck , "cpsgrprecheck")
DECLARE_CONSTANT_QSTRING(cmd_name_cpsgrs , "cpsgrs")
DECLARE_CONSTANT_QSTRING(cmd_name_cfgvarpacks , "cfgvarpacks")
DECLARE_CONSTANT_QSTRING(cmd_name_cfgvarpack , "cfgvarpack")
DECLARE_CONSTANT_QSTRING(cmd_name_cfgvars , "cfgvars")
DECLARE_CONSTANT_QSTRING(cmd_name_doc , "doc")
DECLARE_CONSTANT_QSTRING(cmd_name_evalvars , "evalvars")
DECLARE_CONSTANT_QSTRING(cmd_name_getmssn , "getmssn")
DECLARE_CONSTANT_QSTRING(cmd_name_getmssnvldtrs , "getmssnvldtrs")
DECLARE_CONSTANT_QSTRING(cmd_name_getmssnmdfrs , "getmssnmdfrs")
DECLARE_CONSTANT_QSTRING(cmd_name_getmssnanlyzrs , "getmssnanlyzrs")
DECLARE_CONSTANT_QSTRING(cmd_name_getmssnplnnrs , "getmssnplnnrs")
DECLARE_CONSTANT_QSTRING(cmd_name_getsta , "getsta")
DECLARE_CONSTANT_QSTRING(cmd_name_getstasnap , "getstasnap")
DECLARE_CONSTANT_QSTRING(cmd_name_help , "help")
DECLARE_CONSTANT_QSTRING(cmd_name_info , "info")
DECLARE_CONSTANT_QSTRING(cmd_name_layout , "layout")
DECLARE_CONSTANT_QSTRING(cmd_name_lscards , "lscards")
DECLARE_CONSTANT_QSTRING(cmd_name_lscardgrps , "lscardgrps")
DECLARE_CONSTANT_QSTRING(cmd_name_lscfgv , "lscfgv")
DECLARE_CONSTANT_QSTRING(cmd_name_lsf , "lsf")
DECLARE_CONSTANT_QSTRING(cmd_name_lslnk , "lslnk")
DECLARE_CONSTANT_QSTRING(cmd_name_altlnk , "altlnk")
DECLARE_CONSTANT_QSTRING(cmd_name_lppr , "lppr")
DECLARE_CONSTANT_QSTRING(cmd_name_lsfnwk , "lsfnwk")
DECLARE_CONSTANT_QSTRING(cmd_name_lsmode , "lsmode")
DECLARE_CONSTANT_QSTRING(cmd_name_lssta , "lssta")
DECLARE_CONSTANT_QSTRING(cmd_name_quit , "quit")
DECLARE_CONSTANT_QSTRING(cmd_name_role , "role")
DECLARE_CONSTANT_QSTRING(cmd_name_setmssn , "setmssn")
DECLARE_CONSTANT_QSTRING(cmd_name_start , "start")
DECLARE_CONSTANT_QSTRING(cmd_name_startlogging , "startlogging")
DECLARE_CONSTANT_QSTRING(cmd_name_stop , "stop")
DECLARE_CONSTANT_QSTRING(cmd_name_stoplogging , "stoplogging")
DECLARE_CONSTANT_QSTRING(cmd_name_tglbe , "tglbe")
DECLARE_CONSTANT_QSTRING(cmd_name_version , "version")
DECLARE_CONSTANT_QSTRING(cmd_name_getcardsta , "getcardsta")
DECLARE_CONSTANT_QSTRING(cmd_name_getloc0 , "getloc0")
DECLARE_CONSTANT_QSTRING(cmd_name_setloc0 , "setloc0")
DECLARE_CONSTANT_QSTRING(cmd_name_getlocn , "getlocn")
DECLARE_CONSTANT_QSTRING(cmd_name_setlocn , "setlocn")
DECLARE_CONSTANT_QSTRING(cmd_name_initfnwk , "initfnwk")
DECLARE_CONSTANT_QSTRING(cmd_name_flush_logs , "flushlogs")
DECLARE_CONSTANT_QSTRING(cmd_name_getfunc , "getfunc")
DECLARE_CONSTANT_QSTRING(cmd_name_setfunc , "setfunc")
DECLARE_CONSTANT_QSTRING(cmd_name_lsmpdns , "lsmpdns")
DECLARE_CONSTANT_QSTRING(cmd_name_getmssncfg , "getmssncfg")
DECLARE_CONSTANT_QSTRING(cmd_name_getmssnsta , "getmssnsta")
DECLARE_CONSTANT_QSTRING(cmd_name_getmssnenv , "getmssnenv")
DECLARE_CONSTANT_QSTRING(cmd_name_statecheckbrief , "stachkbrief")
DECLARE_CONSTANT_QSTRING(cmd_name_quitfunc , "quitfunc")
DECLARE_CONSTANT_QSTRING(cmd_name_cgrp , "cgrp")
DECLARE_CONSTANT_QSTRING(cmd_input_cgrpname , "cgrpname")

DECLARE_CONSTANT_QSTRING(cmd_cgrpcsgr_mapping , "cgrpcsgrmapping")
DECLARE_CONSTANT_QSTRING(cmd_cgrpcsgr_mapping_input_slot , "inputSlot")
DECLARE_CONSTANT_QSTRING(cmd_cgrpcsgr_mapping_cpsgrsig , "cpsgrsig")
DECLARE_CONSTANT_QSTRING(cmd_cgrpcsgr_mapping_cpsgrdisplay , "cpsgrdisplay")

DECLARE_CONSTANT_QSTRING(cmd_name_cypher , "cypher")
DECLARE_CONSTANT_QSTRING(cmd_name_cyphers , "cyphers")
DECLARE_CONSTANT_QSTRING(cmd_name_cypher_status , "cypherstatus")
DECLARE_CONSTANT_QSTRING(cmd_name_mssnrt , "mssnrt")
DECLARE_CONSTANT_QSTRING(cmd_name_setsta , "setsta")
DECLARE_CONSTANT_QSTRING(cmd_name_login , "login")
DECLARE_CONSTANT_QSTRING(cmd_name_logout , "logout")
DECLARE_CONSTANT_QSTRING(cmd_name_setq , "setq")
DECLARE_CONSTANT_QSTRING(cmd_name_setusernote , "setusernote")
DECLARE_CONSTANT_QSTRING(cmd_name_queue_msg , "queuemsg")

DECLARE_CONSTANT_QSTRING(cmd_card_sig , "cardsig")
DECLARE_CONSTANT_QSTRING(cmd_card_values , "values")
DECLARE_CONSTANT_QSTRING(cmd_card_checks , "checks")
DECLARE_CONSTANT_QSTRING(cmd_cpsgr_sigs , "cpsgrSigs")

DECLARE_CONSTANT_QSTRING(state_value_uri_separator , "/")
DECLARE_CONSTANT_QSTRING(cmd_getsta_value , "value")
DECLARE_CONSTANT_QSTRING(cmd_getsta_check , "check")
DECLARE_CONSTANT_QSTRING(cmd_getsta_path , "path")
DECLARE_CONSTANT_QSTRING(cmd_getsta_cycles , "cycles"   );
DECLARE_CONSTANT_QSTRING(cmd_getsta_passivation , "passivation"   );
DECLARE_CONSTANT_QSTRING(cmd_getsta_period , "period"   );
DECLARE_CONSTANT_QSTRING(cmd_getsta_diff   , "different");


DECLARE_CONSTANT_QSTRING(cmd_setsta_value , "value")
DECLARE_CONSTANT_QSTRING(cmd_setsta_path , "path")

DECLARE_CONSTANT_QSTRING(fmnwk_lkkey , "lkkey")
DECLARE_CONSTANT_QSTRING(fmnwk_fkey , "fkey")
DECLARE_CONSTANT_QSTRING(fmnwk_status , "status")
DECLARE_CONSTANT_QSTRING(fmnwk_result , "result")
DECLARE_CONSTANT_QSTRING(fmnwk_link_lostrate , "lostrate")
DECLARE_CONSTANT_QSTRING(fmnwk_links , "links")
DECLARE_CONSTANT_QSTRING(fmnwk_link_alts , "linkAlts")
DECLARE_CONSTANT_QSTRING(link_voucher , "lnkvchr")

DECLARE_CONSTANT_QSTRING(cmd_pair_input_jo , "cmdPairInput")
DECLARE_CONSTANT_QSTRING(cmd_pair_output_jo , "cmdPairOutput")

DECLARE_CONSTANT_QSTRING(cmd_cfgvarname , "cfgvarname")
DECLARE_CONSTANT_QSTRING(cmd_consensus , "consensus")
DECLARE_CONSTANT_QSTRING(cmd_cnsnsssta , "cnsnsssta")
DECLARE_CONSTANT_QSTRING(cmd_cfgvarnames , "cfgvarnames")
DECLARE_CONSTANT_QSTRING(cmd_cfgvarpacks , "cfgvarpacks")
DECLARE_CONSTANT_QSTRING(cmd_cfgvar_issues , "issues")
DECLARE_CONSTANT_QSTRING(cmd_cfgvars , "cfgvars")

enum COMMAND_PRECALL_ISSUE {

    E_COMMAND_PRECALL_OK = 0,
    E_COMMAND_PRECALL_BAD_CALLER_SUBJECT = 1,
    E_COMMAND_PRECALL_PERMISSION_DENIED  = 2,

};

struct CommandPrecallIssueHelper : QMap<COMMAND_PRECALL_ISSUE, QString> {

    CommandPrecallIssueHelper() {
        operator[](E_COMMAND_PRECALL_OK)                  = "OK";
        operator[](E_COMMAND_PRECALL_BAD_CALLER_SUBJECT)  = "Bad Caller Subject.";
        operator[](E_COMMAND_PRECALL_PERMISSION_DENIED)   = "Permission Denied.";
    }
};

DECLARE_CONSTANT_STRUCT_TYPEDEF(CommandPrecallIssueHelper , command_precall_issue_helper)

#define NOT_AUTHORIZED_RETURN(inputjo) \
    auto auth = aos::Command::prepare_call(inputjo); \
    if (auth != E_COMMAND_PRECALL_OK) { \
        return this->not_authorized(auth); \
    }

}

#endif // AOS_KERNEL_CMD_GLOBAL_H
