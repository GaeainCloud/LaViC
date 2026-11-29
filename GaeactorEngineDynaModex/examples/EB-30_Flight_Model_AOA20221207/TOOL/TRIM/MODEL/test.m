tws = find_system('Normal/Views','BlockType','ToWorkspace');

Ports = get_param(tws,'PortHandles');

mux = get_param(get_param(Ports{1,1}.Inport, 'Line'),'SrcBlockHandle');% Mux

porthandles = get_param(mux, 'PortHandles');

inporthandles = porthandles.Inport;

varlist = [];
for i = 1 : length(inporthandles)
    inport = inporthandles(i);
    line = get_param(inport, 'Line');
    src = get_param(line, 'SrcBlockHandle');
    varlist = [varlist;cellstr(get_param(src, 'GotoTag'))];
end