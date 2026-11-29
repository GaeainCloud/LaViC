package com.gaea.service.eval;



import com.gaea.eval.pojo.EvalComponent;

import java.util.List;
import java.util.Map;

public interface EvalComponentService {
    Map<String,List<EvalComponent>> getAllComponent();

    EvalComponent saveComponent(EvalComponent evalComponent);
}
