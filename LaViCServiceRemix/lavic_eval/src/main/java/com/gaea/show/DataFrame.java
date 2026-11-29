package com.gaea.show;


import org.taskflow.core.operator.IOperator;

public class DataFrame implements IOperator<Object, Object> {
    @Override
    public Object execute(Object param) throws Exception {
        return param;
    }
}
