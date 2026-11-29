#!/bin/bash

protocbin=../../phos-3rd/protoc-3.19.3-win64/bin/protoc.exe

$protocbin --cpp_out=dllexport_decl=PHOS_ENGINE_EX_EXPORT:./out --proto_path=../protos engine.proto engine_enum.proto engine_param.proto engine_filler.proto engine_checksum.proto engine_frame_template.proto


