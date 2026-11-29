#!/bin/bash
initialize_plugin() {
	target="scriptfunx_${scriptfunx_name}"
	base="./scriptfunx_foo"
	header="${base}.h"
	source="${base}.cpp"
	param="s/scriptfunx_foo/scriptfunx_${scriptfunx_name}/g"
	echo "${param}"
	cat $header | sed "${param}" > "${target}.h"
	cat $source | sed "${param}" > "${target}.cpp"
	
	# append plugin to aos-plugin.pro file
	# echo "${target} \\" >> aos-plugins.pro
}

read -p "scriptfunx name?" scriptfunx_name
echo "create scriptfunx ${scriptfunx_name}"
initialize_plugin $scriptfunx_name;

