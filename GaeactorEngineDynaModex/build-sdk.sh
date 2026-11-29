#default orign and target file path
platfrom=win64
src=./
dst=./sdk/DynaModex

rm -rf './sdk'

######################################## customer config area begin ###############################################
# (1) origin and target file path, should use '/' but not '\'


mkdir -p $dst

# (2) copy file type list
copyFileList=(
	'h'
	'hpp'
	'pro'
	'json'
	'pri'
	'sdk-cognitivecluster.pri'
	'sdk-cognitivecluster-plugin-install.pri'
	'sdk-commcluster.pri'
	'sdk-commcluster-plugin-install.pri'
	'sdk-sensorcluster.pri'
	'sdk-sensorcluster-plugin-install.pri'
	'sdk-sensorfusionunit-plugin-install.pri'
	'sdk-gaeacomm.pri'
	'sdk-freqdist.pri'
	'sdk-freqdist-plugin-install.pri'
	'sdk-freqhopping-plugin-install.pri'
	'sdk-gaingraph.pri'
	'sdk-gaingraph-plugin-install.pri'
	'sdk-heightevent.pri'
	'sdk-heightevent-plugin-install.pri'
	'sdk-propagator.pri'
	'sdk-propagator-plugin-install.pri'
	'sdk-rcs.pri'
	'sdk-rcs-plugin-install.pri'
	'sdk-instagent.pri'
	'sdk-iagnt-dynamics-plugin-install.pri'
	'sdk-iagnt-pathplanners-plugin-install.pri'
	'sdk-iagnt-rschedulers-plugin-install.pri'
	'sdk-iagnt-vardecorators-plugin-install.pri'
	'sdk-armadillo.pri'
	'sdk-spline.pri'
	'sdk-gaeactor-utils-heads.pri'
	#'sdk-gaeactor-comm.pri'
	#'sdk-gaeactor-utils.pri'
)
copyFileListSize=${#copyFileList[*]}

# (3) ignore catalog list
ignoreDirList=(
		'projects'
		'dyniel'
		'cognitivecluster-plugins'
		'commcluster-plugins'
		'freqdist-plugins'
		'gaingraph-plugins'
		'heightevent-plugins'
		'instagent-plugins-dynamics'
		'instagent-plugins-pathplanners'
		'instagent-plugins-rschedulers'
		'instagent-plugins-vardecorators'
		'RCS-plugins'
		'propagator-plugins'
		'sensorcluster-plugins'
        'cgntviff_foo'
        'cgntvkg_foo'
        'cgntvswsigf_foo'
		'cmmstk1dlk_foo'
        'cmmstk2nwk_foo'
        'cmmstk3tsf_foo'
        'cmmstk4app_foo'
		'freqdist_foo'
		'freqhopping_foo'
		'gaingraph_foo'
		'heightevent_foo'
		'propagator_foo'
		'rcs_foo'
		'sensorcluster_foo'
		'sensorfusionunit_foo'
		'gaingraph_foo'
		'instagent'
		'BehaviorTree'
		'DataFusioner'
		'InstagentScript'
		'IntelligenceBoard'
		'MissionManagers'
        'iagnt_dynamics_foo'
        'iagnt_pathplanner_foo'
        'iagnt_rscheduler_foo'
        'iagnt_vardecorator_foo'
		'gaeacomm'
		'cognitivecluster'
		'commcluster'
		'sensorcluster'
		'freqdist'
		'gaingraph'
		'heightevent'
		'propagator'
		'RCS'
)
ignoreDirListSize=${#ignoreDirList[*]}

# if the script file is double cliecked to execute, the path is automatically splited joint '/'
for (( i = 0; i < ignoreDirListSize; i++))
do
	ignoreDirList+=(${ignoreDirList[i]}'/')
done

ignoreDirList+=('.')
ignoreDirList+=('..')
ignoreDirListSize=${#ignoreDirList[*]}


######################################### customer config area end ################################################

traverse_dir()
{
	local filepath=$1
	local validDirName=false

	for file in `ls $filepath`
	do
		if [ -d $filepath/$file ] # if $filepath/$file is a directory
		then
            for (( i = 0; i < ignoreDirListSize; i++ ))
			do
				if [[ $file = ${ignoreDirList[i]} ]] # charge by Regular expressions
				then
					# echo 'traverse_dir in directory '$filepath/$file
					traverse_dir $filepath/$file
				fi
			done
		else # if $filepath/$file is a file
			# echo 'copy files in directory '$file
			check_suffix $filepath/$file
		fi
	done
}

check_suffix()
{
	local file=$1
	local validFileType=false;

	for (( i = 0; i < copyFileListSize; i++ ))
	do
		if [ "${file##*.}"x = ${copyFileList[i]}x ]
		then
			validFileType=true;
		fi
	done
	if [[ $file =~ .*_foo.cpp ]]
	then
		validFileType=true;
	fi
	if [ $validFileType = true ]
	then
		# Dest directory, keep the relative path, use regex expression to replace string
		local tmpDst=${file/$src/$dst}
		# Create the path when it doesn't exists
		create_dir $tmpDst
		# Copy file to dest directory
		cp $file $tmpDst


		#echo "copy file: "$file
		# if the $file 
		# 	1. ends with 'h' or 'hpp'
		# AND
		#   2. the file base name ends with `foo` like some_plugin_foo.h
		# then change the filename to corresponding cpp file like `some_plugin_foo.cpp` file and copy the file to dest directory
		if [[ "${file##*.}"x = 'h'x || "${file##*.}"x = 'hpp'x ]] && [[ $file =~ .*_foo\.[h|hpp|cpp]$ ]]
		then
			local baseName=${file##*/}
			local baseName=${baseName%.*}
			if [[ $baseName =~ .*_foo$ ]]
			then
				local cppFile=${tmpDst%.*}'.cpp'
				# cp $file $cppFile
				#echo "copy file: "$file
			fi
			# go to the grandparent directory of $file 
			# and copy all the sh files in the grandparent directory 
			# to the dest grandparent directory
			local grandSrcParentDir=${file%/*/*}
			local grandDstParentDir=${tmpDst%/*/*}
			# echo grandSrcParentDir: $grandSrcParentDir
			echo 'copy sh files in directory '$grandSrcParentDir
			for shFile in `ls $grandSrcParentDir | grep '\.sh$'`
			do
				cp $grandSrcParentDir/$shFile $grandDstParentDir
				echo "copy file: "$grandSrcParentDir/$shFile
			done
		fi
	fi
}

create_dir()
{
	local dir=$1

	if [ -d $dir ]
	then
		echo 'mkdir -p:' $dir
		mkdir -p $dir
	else
		# If `dir` is not a directory, then create its parent directory
		local tmpDir=`dirname $dir`
		#echo 'mkdir', $tmpDir
		mkdir -p $tmpDir
	fi
}

clear_projects_dir()
{
	local filepath=$1
	local validDirName=false

	for file in `ls $filepath`
	do
		if [ -d $filepath/$file ] # if $filepath/$file is a directory
		then		
			echo 'keep in directory '$filepath/$file
		else # if $filepath/$file is a file
		
			local validFileType=false;
            for (( i = 0; i < copyFileListSize; i++ ))
			do
				if [[ $file == ${copyFileList[i]} ]] # charge by Regular expressions
				then
					validFileType=true;
				fi
			done
			if [ $validFileType = false ]
			then
				echo 'clear in directory '$file/${copyFileList[i]}
				rm -f $filepath/$file
			fi
		fi
	done
}




build_gaea_include()
{
	local filepath=$1
	local tmpDst=${dst}'/../bin/'${platfrom}'/sdk/src/dyniel/'
	mv ${dst}$filepath ${tmpDst}
}

build_3rd_include()
{
	local filepath=$1	
	local tmpDst=${dst}'/../3rd/'${platfrom}'/'
	cp -rf ${src}'../3rd/'${platfrom}'/'$filepath ${tmpDst}
}


build_gaea_lib()
{
	local file=$1	
	
	local dir_debug=${dst}'/../bin/'${platfrom}'/sdk/lib/debug/'
	mkdir -p ${dir_debug}
	local tmpDst_debug=$dir_debug$file	
	cp ${src}'../bin/'${platfrom}'/sdk/lib/debug/'$file ${tmpDst_debug}

	local dir_release=${dst}'/../bin/'${platfrom}'/sdk/lib/release/'
	mkdir -p ${dir_release}
	local tmpDst_release=$dir_release$file
	cp ${src}'../bin/'${platfrom}'/sdk/lib/release/'$file ${tmpDst_release}
}

echo '************ start copy files *************'
echo 'src filePath: '$src
echo 'dst filePath: '$dst
# Source directory
######################################################################33

traverse_dir $src
######################################################################33

clear_projects_dir ${dst}'/projects'

######################################################################33

rm -rf ${dst}'/../bin/'${platfrom}'/sdk/src/dyniel'
mkdir -p ${dst}'/../bin/'${platfrom}'/sdk/src/dyniel'

build_gaea_include '/dyniel/instagent'
build_gaea_include '/dyniel/gaeacomm'
build_gaea_include '/dyniel/cognitivecluster'
build_gaea_include '/dyniel/commcluster'
build_gaea_include '/dyniel/sensorcluster'
build_gaea_include '/dyniel/freqdist'
build_gaea_include '/dyniel/gaingraph'
build_gaea_include '/dyniel/heightevent'
build_gaea_include '/dyniel/propagator'
build_gaea_include '/dyniel/RCS'

######################################################################33
gaeactor_utils_head=${dst}'/../bin/'${platfrom}'/sdk/src/gaeactor-utils'
rm -rf ${gaeactor_utils_head}
mkdir -p ${gaeactor_utils_head}


cp ${src}'../bin/'${platfrom}'/sdk/src/gaeactor-utils/transformdata_define.h' ${gaeactor_utils_head}
cp ${src}'../bin/'${platfrom}'/sdk/src/gaeactor-utils/head_define.h' ${gaeactor_utils_head}
cp ${src}'../bin/'${platfrom}'/sdk/src/gaeactor-utils/base_define.h' ${gaeactor_utils_head}
cp ${src}'../bin/'${platfrom}'/sdk/src/gaeactor-utils/internal_transformdata_define.h' ${gaeactor_utils_head}


#gaeactor_comm=${dst}'/../bin/'${platfrom}'/sdk/src/gaeactor-comm'
#rm -rf ${gaeactor_comm}
#mkdir -p ${gaeactor_comm}
#cp -r ${src}'../bin/'${platfrom}'/sdk/src/gaeactor-comm' ${dst}'/../bin/'${platfrom}'/sdk/src/'


#gaeactor_utils=${dst}'/../bin/'${platfrom}'/sdk/src/gaeactor-utils'
#rm -rf ${gaeactor_utils}
#mkdir -p ${gaeactor_utils}
#cp -r ${src}'../bin/'${platfrom}'/sdk/src/gaeactor-utils' ${dst}'/../bin/'${platfrom}'/sdk/src/'


######################################################################33

build_gaea_lib 'instagent.lib'
build_gaea_lib 'gaeacomm.lib'
build_gaea_lib 'cognitivecluster.lib'
build_gaea_lib 'commcluster.lib'
build_gaea_lib 'sensorcluster.lib'
build_gaea_lib 'freqdist.lib'
build_gaea_lib 'gaingraph.lib'
build_gaea_lib 'heightevent.lib'
build_gaea_lib 'propagator.lib'
build_gaea_lib 'RCS.lib'
#build_gaea_lib 'gaeactor-comm.lib'
#build_gaea_lib 'gaeactor-utils.lib'
######################################################################33

tird=${dst}'/../3rd/'${platfrom}'/'
rm -rf ${tird}
mkdir -p ${tird}

build_3rd_include 'armadillo-12.6.2'
build_3rd_include 'cxx-spline-master'

######################################################################33
rm -rf ${dst}'/sample1.json'
rm -rf ${dst}'/dyniel/dyniel/'
######################################################################

reset_pro()
{
	local filepath=$1
	rm -rf ${dst}${filepath}
	touch ${dst}${filepath}
}

reset_pro '/dyniel/dyniel.pro'

echo -e "TEMPLATE = subdirs\n\
SUBDIRS += \\
	cognitivecluster-plugins \\
	freqdist-plugins \\
	gaingraph-plugins \\
	heightevent-plugins \\
	instagent-plugins-dynamics \\
	instagent-plugins-pathplanners \\
	instagent-plugins-rschedulers \\
	instagent-plugins-vardecorators \\
	sensorcluster-plugins \\
	propagator-plugins \\
	commcluster-plugins \\
	RCS-plugins" >>${dst}'/dyniel/dyniel.pro'
######################################################################
reset_pro '/dyniel/commcluster-plugins/commcluster-plugins.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	cmmstk1dlk_foo \\
	cmmstk2nwk_foo \\
	cmmstk3tsf_foo \\
	cmmstk4app_foo" >>${dst}'/dyniel/commcluster-plugins/commcluster-plugins.pro'

######################################################################
reset_pro '/dyniel/sensorcluster-plugins/sensorcluster-plugins.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	sensorcluster_foo \\
	sensorfusionunit_foo" >>${dst}'/dyniel/sensorcluster-plugins/sensorcluster-plugins.pro'

######################################################################
reset_pro '/dyniel/cognitivecluster-plugins/cognitivecluster-plugins.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	cgntviff_foo \\
	cgntvkg_foo \\
	cgntvswsigf_foo" >>${dst}'/dyniel/cognitivecluster-plugins/cognitivecluster-plugins.pro'

######################################################################
reset_pro '/dyniel/freqdist-plugins/freqdist-plugins.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	freqdist_foo \\
	freqhopping_foo" >>${dst}'/dyniel/freqdist-plugins/freqdist-plugins.pro'	
	
######################################################################
reset_pro '/dyniel/gaingraph-plugins/gaingraph-plugins.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	gaingraph_foo" >>${dst}'/dyniel/gaingraph-plugins/gaingraph-plugins.pro'	

	
######################################################################
reset_pro '/dyniel/heightevent-plugins/heightevent-plugins.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	heightevent_foo" >>${dst}'/dyniel/heightevent-plugins/heightevent-plugins.pro'	

	
######################################################################
reset_pro '/dyniel/propagator-plugins/propagator-plugins.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	propagator_foo" >>${dst}'/dyniel/propagator-plugins/propagator-plugins.pro'	

	
######################################################################
reset_pro '/dyniel/RCS-plugins/RCS-plugins.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	rcs_foo" >>${dst}'/dyniel/RCS-plugins/RCS-plugins.pro'	

######################################################################
reset_pro '/dyniel/instagent-plugins-dynamics/instagent-plugins-dynamics.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	iagnt_dynamics_foo" >>${dst}'/dyniel/instagent-plugins-dynamics/instagent-plugins-dynamics.pro'	

######################################################################
reset_pro '/dyniel/instagent-plugins-pathplanners/instagent-plugins-pathplanners.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	iagnt_pathplanner_foo" >>${dst}'/dyniel/instagent-plugins-pathplanners/instagent-plugins-pathplanners.pro'	

######################################################################
reset_pro '/dyniel/instagent-plugins-rschedulers/instagent-plugins-rschedulers.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	iagnt_rscheduler_foo" >>${dst}'/dyniel/instagent-plugins-rschedulers/instagent-plugins-rschedulers.pro'	

######################################################################
reset_pro '/dyniel/instagent-plugins-vardecorators/instagent-plugins-vardecorators.pro'
echo -e "TEMPLATE = subdirs \n\
SUBDIRS += \\
	iagnt_vardecorator_foo" >>${dst}'/dyniel/instagent-plugins-vardecorators/instagent-plugins-vardecorators.pro'	
echo '************* copy finished ***************'
