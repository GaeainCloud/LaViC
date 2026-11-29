::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc CommStackFrameElement.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc AgentRelationInfo.proto
..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc AgentPositionInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc AgentCommSnrInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc CommStackFrameResultElement.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc SimParamsInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc MparFrame.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc ProcessTransInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc DebugInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc CustomTransInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc SARMotionInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc -I=. --cpp_out=.\protoc MPARMotionInfo.proto

::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc --js_out=import_style=commonjs,binary:.\protoc_javascript CommStackFrameElement.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc --js_out=import_style=commonjs,binary:.\protoc_javascript AgentRelationInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc  --js_out=import_style=commonjs,binary:.\protoc_javascript AgentPositionInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc  --js_out=import_style=commonjs,binary:.\protoc_javascript AgentCommSnrInfo.proto
::..\..\..\3rd\win64\ecal-5.12.4\bin\release\protoc --js_out=import_style=commonjs,binary:.\protoc_javascript CommStackFrameResultElement.proto
