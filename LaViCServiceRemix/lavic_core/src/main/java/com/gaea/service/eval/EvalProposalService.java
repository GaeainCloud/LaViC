package com.gaea.service.eval;


import com.gaea.eval.dto.EvalResultDto;
import com.gaea.eval.pojo.EvalComponent;
import com.gaea.eval.pojo.EvalProposal;
import org.springframework.data.domain.Page;

public interface EvalProposalService {
    Page<EvalProposal> getAllEvalProposal(String evalSchemaName, String pageNum, String pageSize);

    EvalProposal saveEvalProposal(EvalProposal evalProposal,String userId);

    EvalProposal updateEvalProposal(EvalProposal evalProposal, String userId);

    EvalProposal getEvalProposalById(String id);

    boolean removeEvalProposal(String id);

    EvalProposal runEvalProposal(String evalSchemaSig);

    EvalProposal updateJsonData(EvalResultDto evalResult);
}
