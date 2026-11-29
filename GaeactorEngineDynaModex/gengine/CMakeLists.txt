# gengine 配置
add_subdirectory(phos-core)
add_subdirectory(phos-plugins)
add_subdirectory(genginecore)
add_subdirectory(genginetool)

add_dependencies(genginecore phos-core)
add_dependencies(genginetool phos-core genginecore)

add_dependencies(aosk_checksum_ccitt_16 phos-core)
add_dependencies(aosk_checksum_sum_based8 phos-core)
add_dependencies(aosk_checksum_sum_lower8 phos-core)
add_dependencies(aosk_checksum_tcpip_mac_fcs phos-core)
add_dependencies(aosk_checksum_xor_lower8 phos-core)
