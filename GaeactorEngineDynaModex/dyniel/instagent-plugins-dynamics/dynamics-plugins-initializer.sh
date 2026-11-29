#!/bin/bash
initialize_plugin() {
	target="iagnt_${plugin_type}_${plugin_name}"
	mkdir -p "./${target}"
	base="./iagnt_${plugin_type}_foo/iagnt_${plugin_type}_foo"
	header="${base}.h"
	source="${base}.cpp"
	pro="${base}.pro"
	json="${base}.json"
	param="s/iagnt_${plugin_type}_foo/iagnt_${plugin_type}_${plugin_name}/g"
	echo "${param}"
	cat $header | sed "${param}" > $target/"${target}.h"
	cat $source | sed "${param}" > $target/"${target}.cpp"
	cat $pro | sed "${param}" > $target/"${target}.pro"
	cat $json | sed "${param}" > $target/"${target}.json"

	# there is pluginSignature in the json file, each time create a new plugin, the signature should be changed
	# so we use the following command to generate a new signature
	# the new signature is random string with length 20 (characters and numbers)with a prefix dynamics_
	
	# signature="dynamics_$(cat /dev/urandom | tr -dc '[:alpha:]' | fold -w 20 | head -n 1)"
	signature="dynamics_$(cat /dev/urandom | tr -dc '[:alnum:]' | fold -w 20 | head -n 1)"
	echo "${signature}"

	# replace the signature in the json file, NOTE: the signature is initiated with a dynamics_ prefix
	# the signature should be replaced in the json file

	sed -i "s/\"pluginSignature\" : \"dynamics_[a-zA-Z0-9]\{20\}\"/\"pluginSignature\" : \"${signature}\"/g" $target/"${target}.json"
	
	# append plugin to aos-plugin.pro file
	echo "${target} \\" >> instagent-plugins-dynamics.pro
}

# read -p "plugin type?" plugin_type
# read -p "plugin name?" plugin_name
plugin_type=$1
plugin_name=$2
case $plugin_type in
	dynamics) 
	echo "create dynamics plugin ${plugin_type} with name ${plugin_name}"
	initialize_plugin $plugin_type $plugin_name;;
esac

