#ifndef AOS_KERNEL_GLOBAL_CALLINGGROUP_LAYOUTS_H
#define AOS_KERNEL_GLOBAL_CALLINGGROUP_LAYOUTS_H

#include <QString>
#include "aos_kernel_global_base.h"
namespace aos {

DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups1x3 , "ButtonGroup1x3")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups1x4 , "ButtonGroup1x4")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups1x5 , "ButtonGroup1x5")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups1x6 , "ButtonGroup1x6")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups1x7 , "ButtonGroup1x7")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups1x8 , "ButtonGroup1x8")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups1x9 , "ButtonGroup1x9")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups2x2 , "ButtonGroup2x2")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups2x3 , "ButtonGroup2x3")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups2x4 , "ButtonGroup2x4")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_buttongroups3x3 , "ButtonGroup3x3")

DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_mouse_trace_pad , "MouseTracePad")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_servo_ctrl_pad  , "ServoCtrlPad")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_soft_position_pad , "SoftPositionPad")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_name_soft_point_pad , "SoftPointPad")

DECLARE_CONSTANT_QSTRING(cgrp_lyt_suffix , ".layout.json")


DECLARE_CONSTANT_QSTRING(cgrp_lyt_name , "name")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_input_slots , "inputSlots")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_action , "action")

DECLARE_CONSTANT_QSTRING(cgrp_lyt_subdir_callinggourps , "callinggroups")
DECLARE_CONSTANT_QSTRING(cgrp_lyt_subdir_videos , "videos")

}


#endif // AOS_KERNEL_GLOBAL_CALLINGGROUP_LAYOUTS_H
