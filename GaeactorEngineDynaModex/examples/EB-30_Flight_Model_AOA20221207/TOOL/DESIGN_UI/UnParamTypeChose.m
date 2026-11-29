function UnParamTypeChose(UnParam,UncertParam,UnParamListParam,UnParamListIndex,UnParamListSubIndex)
    global UnParamDistType
    persistent type MinTemp MaxTemp
    if(UnParam.Type == 0)
        set(UnParam.TypeName{1},'Value',1);
        set(UnParam.TypeName{2},'Value',0);
        set(UnParam.TypeName{3},'Value',0);
        set(UnParam.TypeName{4},'Value',0);
%         type = 'Uniform';
        
        set(UnParam.TypeStr{1},'String','Value:');
        set(UnParam.TypeStr{2},'Visible','off');
        set(UnParam.TypeStr{2},'String','Max:');
%         UnParamListSub_index = get(UnParamListName,'Value');
        ParamName = char(UnParamListParam{1,UnParamListIndex}(UnParamListSubIndex));
        eval(['MinTemp = UncertParam.',ParamName,'(2);']);
        eval(['MaxTemp = UncertParam.',ParamName,'(2);']);
        set(UnParam.TypeVal{1},'String',num2str(MinTemp));
        set(UnParam.TypeVal{2},'Visible','off');
        set(UnParam.TypeVal{2},'String',num2str(MaxTemp));
        
        UnParamDistType.List{UnParamListIndex}(UnParamListSubIndex) = 0;
    elseif(UnParam.Type == 1)
        set(UnParam.TypeName{1},'Value',0);
        set(UnParam.TypeName{2},'Value',1);
        set(UnParam.TypeName{3},'Value',0);
        set(UnParam.TypeName{4},'Value',0);
%         type = 'Uniform';
        
        set(UnParam.TypeStr{1},'String','Min:');
        set(UnParam.TypeStr{2},'Visible','on');
        set(UnParam.TypeStr{2},'String','Max:');
%         UnParamList_index = get(UnParamListName,'Value');
        ParamName = char(UnParamListParam{1,UnParamListIndex}(UnParamListSubIndex));
        eval(['MinTemp = UncertParam.',ParamName,'(1);']);
        eval(['MaxTemp = UncertParam.',ParamName,'(3);']);
        set(UnParam.TypeVal{1},'String',num2str(MinTemp));
        set(UnParam.TypeVal{2},'Visible','on');
        set(UnParam.TypeVal{2},'String',num2str(MaxTemp));
        
        UnParamDistType.List{UnParamListIndex}(UnParamListSubIndex) = 1;
    elseif(UnParam.Type == 2)
        set(UnParam.TypeName{1},'Value',0);
        set(UnParam.TypeName{2},'Value',0);
        set(UnParam.TypeName{3},'Value',1);
        set(UnParam.TypeName{4},'Value',0);
%         type = 'Normal';
        
        set(UnParam.TypeStr{1},'String','¦Ì:');
        set(UnParam.TypeStr{2},'Visible','on');
        set(UnParam.TypeStr{2},'String','¦Ò:');
%         UnParamList_index = get(UnParamListName,'Value');
        ParamName = char(UnParamListParam{1,UnParamListIndex}(UnParamListSubIndex));
        eval(['miu = UncertParam.',ParamName,'(2);']);
        set(UnParam.TypeVal{1},'String',num2str(miu));
        mu = get(UnParam.TypeVal{1},'String');
        set(UnParam.TypeVal{2},'Visible','on');
        set(UnParam.TypeVal{2},'String',num2str(1));
        sigma = get(UnParam.TypeVal{2},'String');

        UnParamDistType.List{UnParamListIndex}(UnParamListSubIndex) = 2;
    elseif(UnParam.Type == 3)
        set(UnParam.TypeName{1},'Value',0);
        set(UnParam.TypeName{2},'Value',0);
        set(UnParam.TypeName{3},'Value',0);
        set(UnParam.TypeName{4},'Value',1);
%         type = 'Exponetial';
        
        set(UnParam.TypeStr{1},'String','¦Ì:');
        set(UnParam.TypeStr{2},'Visible','off');
        mu = get(UnParam.TypeVal{1},'String');
        set(UnParam.TypeVal{1},'String',num2str(1));
        set(UnParam.TypeVal{2},'Visible','off');
 
        UnParamDistType.List{UnParamListIndex}(UnParamListSubIndex) = 3;
    end
    assignin('base','UncertParam',UncertParam);
end