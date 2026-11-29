import {continuedIndent, indentNodeProp, foldNodeProp, LRLanguage, LanguageSupport,flatIndent, delimitedIndent} from '@codemirror/language';
import { styleTags, tags as t } from '@lezer/highlight';
import { snippetCompletion, completeFromList, ifNotIn } from '@codemirror/autocomplete';
import {parser} from './parser.js';
// import {gaeaHighlight} from './highlight.js'

// 需要自动补全的函数名
const functionKeywords = [
  "acos", "acosh", "asin", "asinh", "atan", "atan2", "atanh",
  "cos", "cosh", "cot", "csc", "sec", "sin", "sinc", "sinh",
  "tan", "tanh", "deg2rad", "rad2deg", "deg2grad", "grad2deg",
    // 添加新的函数关键词
    "absolute_hgt", "relative_hgt", "latitude", "longitude",
    "get_agent_latitude", "get_agent_longitude", "get_agent_relative_hgt",
    "get_agent_runtime_d", "get_agent_runtime_t", "get_agent_speed",
    "get_agent_speed_last_nonzero", "speed", "set_speed", "set_agent_speed",
    "set_delay_trigger_agent_action", "set_delay_trigger_agent_speed", "action",
    "agent_attach", "agent_attach2", "agent_detach", "agent_detach2", "agent_speak",
    "commstack_send", "comm_send", "comm_upsert_contact", "dyn_feat", "dyn_progress",
    "dyn_shift", "end", "exit_navigation", "foo", "var_get_number", "var_set_number",
    "get_agent_var_d", "get_agent_var_number", "get_agent_var_string",
    "get_agent_var_strings_element", "get_agent_var_strings_length",
    "get_stopping_vicinity_dist", "get_target_mean_location", "get_target_modsig",
    "get_target_modsigs_size", "ib_register_aab", "is_missionable", "is_navigating",
    "is_target_known", "navigate", "plot_reset", "plot_show",
    "poi_get_space_occupy_agent", "poi_is_matching_keyword", "poi_remove_space_occupy_agent",
    "poi_set_space_occupy_agent", "poi_var_get_number", "poi_var_get_number_by_location",
    "poi_var_set_number", "protoc_get_param_bytes", "protoc_get_param_double",
    "protoc_get_param_int", "protoc_get_param_str", "protoc_set_param_bytes",
    "protoc_set_param_double", "protoc_set_param_int", "protoc_set_param_str",
    "schedule_is_resource_assigned", "schedule_recycle_resource", "schedule_take_resource",
    "set_agent_lifespan", "set_agent_var_d", "set_agent_var_number", "set_agent_var_string",
    "set_agent_var_strings_by_graphroute_neighbors_ids", "set_agent_var_strings_by_handling_agent_ids",
    "set_agent_var_strings_by_target_ids", "set_target_handling_agent_ids", "set_target_modsig",
    "smd_create_by", "smd_create_by_tmpl", "smd_create_with", "smd_ctrl", "smd_exists",
    "smd_operate_orient", "smd_operate_position", "smd_recycle", "smd_workingmode_set",
    "dbg_print", "dbl2str", "dbl2strex", "int2str", "str2dbl", "str2int", "str2longlong",
    "str_contains", "str_endwith", "str_startwith", "bitwise_and", "bitwise_and_not",
    "bitwise_or", "bitwise_xor",
    
];

// 将函数名映射到自动补全片段
const functionSnippetsWithKeys = functionKeywords.map(fn => 
  snippetCompletion(`${fn}()`, {
    label: fn,
    detail: "function call",
    type: "keyword"
  })
);

//关键字补全
const KeywordsVar = [
  "fbb_alon" , "fbb_alat" , "fbb_ahgt" , "fbb_aref" , "fbb_aid",
   "fbb_abdist" , "fbb_usage" , "fbb_modsig" , "fbb_field",
     "fbb_poi_key" ,"fbb_bid" , "fbb_blon" , "fbb_blat" , "fbb_bhgt",
    "fbb_bref" , "fbb_event_type" , "fbb_event_timestamp" , "fbb_a_sensingid",
    "fbb_self_id" , "fbb_self_iffcode" , "fbb_a_iffcode" , "fbb_b_iffcode",
    "fbb_sensorulidType" , "fbb_entityulidType",
    "WAVE_PTY_USAGE_UNDEFINED" , "WAVE_PTY_USAGE_ECHOSENSE" , "WAVE_PTY_USAGE_INTFERNCE",
    "WAVE_PTY_USAGE_SUPRESSOR" , "WAVE_PTY_USAGE_LASERBURN" , "WAVE_PTY_USAGE_VIBRATION",
    "WAVE_PTY_USAGE_MCRWVBURN" , "WAVE_PTY_USAGE_SHOCKWAVE" , "WAVE_PTY_USAGE_DETECTION",
    "WAVE_PTY_USAGE_EXPLOSION" , "WAVE_PTY_USAGE_SPACEOVRLP" , "WAVE_PTY_USAGE___COMM___",
    "WAVE_PTY_USAGE__INFRARED",
    "FMD_WKMD____SLEEP___" , "FMD_WKMD___SEARCH___" , "FMD_WKMD_COARSETRACK",
    "FMD_WKMD__FINETRACK_" , "FMD_WKMD___LOSTPRC__" , "FMD_WKMD_REFLECTION_",
    "FMD_EVENT_TYPE_ADD_" , "FMD_EVENT_TYPE_REMOVE_" , "FMD_EVENT_TYPE_UPDATE_",
    "AGENT_LIFESPAN_STATUS_VALID" , "AGENT_LIFESPAN_STATUS_INVALID_STOP_STEP",
    "AGENT_LIFESPAN_STATUS_INVALID_STOP_STEP_CLEAR_RES"
];

// 将函数名映射到自动补全片段
const VarSnippetsWithKeys = KeywordsVar.map(fn => 
  snippetCompletion(`${fn}`, {
    label: fn,
    detail: "Keywords",
    type: "keyword"
  })
);

const snippets = [
  /*@__PURE__*/snippetCompletion("function ${name}(${params}) {\n\t${}\n}", {
      label: "function",
      detail: "definition",
      type: "keyword"
  }),
  /*@__PURE__*/snippetCompletion("for (let ${index} = 0; ${index} < ${bound}; ${index}++) {\n\t${}\n}", {
      label: "for",
      detail: "loop",
      type: "keyword"
  }),
  /*@__PURE__*/snippetCompletion("do {\n\t${}\n} while (${})", {
      label: "do",
      detail: "loop",
      type: "keyword"
  }),
  /*@__PURE__*/snippetCompletion("while (${}) {\n\t${}\n}", {
      label: "while",
      detail: "loop",
      type: "keyword"
  }),
  /*@__PURE__*/snippetCompletion("try {\n\t${}\n} catch (${error}) {\n\t${}\n}", {
      label: "try",
      detail: "/ catch block",
      type: "keyword"
  }),
  /*@__PURE__*/snippetCompletion("if (${}) {\n\t${}\n}", {
      label: "if",
      detail: "block",
      type: "keyword"
  }),
  /*@__PURE__*/snippetCompletion("if (${}) {\n\t${}\n} else {\n\t${}\n}", {
      label: "if",
      detail: "/ else block",
      type: "keyword"
  }),
  ...functionSnippetsWithKeys, // 添加函数补全
  ...VarSnippetsWithKeys,
  /*@__PURE__*/snippetCompletion("int functionName(int param1, int param2) {\n\treturn;\n}", {
      label: "int",
      detail: "Function definition",
      type: "keyword"
  }),
  /*@__PURE__*/snippetCompletion("double  functionName(int param1, int param2) {\n\treturn;\n}", {
      label: "double",
      detail: "Function definition",
      type: "keyword"
  }),
  /*@__PURE__*/snippetCompletion("auto functionName(int param1, int param2) {\n\treturn;\n}", {
      label: "auto",
      detail: "Function definition",
      type: "keyword"
  }),
  /*@__PURE__*/snippetCompletion("inline functionName(int param1, int param2) {\n\treturn;\n}", {
    label: "inline",
    detail: "Function definition",
    type: "keyword"
}),

];

const dontComplete = [
  "TemplateString", "String", "RegExp",
  "LineComment", "BlockComment",
  "VariableDefinition", "TypeDefinition", "Label",
  "PropertyDefinition", "PropertyName",
  "PrivatePropertyDefinition", "PrivatePropertyName",
  ".", "?."
];

const key = `break case const continue default delete export extends false finally in instanceof 
let new return static super switch this throw true typeof var yield 
and nand nor not or xor xnor mand mor
int

`

const keywords = /*@__PURE__*/key.replace(/\n/g, ' ').split(" ").map(kw => ({ label: kw, type: "keyword" }));

const language = LRLanguage.define({
  name: "gaea",
  // 可以直接将 parser 给 parser，使用 parser.configure 可配置缩进、折叠、高亮属性
  parser: parser.configure({
    props: [
      // 配置缩进属性，SQLLog不需要进行编辑，也就没有自动缩进的需要
      // indentNodeProp.add({
      //   Message: continuedIndent()
      // }),
      // 配置折叠属性
      foldNodeProp.add({
        // 对“语法文件”中的 Message 规则（日志信息）进行折叠处理
        Message(tree) {
            if (tree.firstChild) {
              return { from: tree.firstChild.to, to: tree.to };
            }
            // 处理 tree.firstChild 为 null 或 undefined 的情况
            return { from: 0, to: tree.to };  // 举例中的处理方式，具体根据实际情况调整
          },
        // 对“语法文件”中的 BlockComment 规则（块注释）进行折叠处理
        BlockComment(tree) { return {from: tree.from + 2, to: tree.to - 2} }
      }),
      /*@__PURE__*/indentNodeProp.add({
          IfStatement: /*@__PURE__*/continuedIndent({ except: /^\s*({|else\b)/ }),
          TryStatement: /*@__PURE__*/continuedIndent({ except: /^\s*({|catch\b|finally\b)/ }),
          LabeledStatement: flatIndent,
          SwitchBody: context => {
              let after = context.textAfter, closed = /^\s*\}/.test(after), isCase = /^\s*(case|default)\b/.test(after);
              return context.baseIndent + (closed ? 0 : isCase ? 1 : 2) * context.unit;
          },
          Block: /*@__PURE__*/delimitedIndent({ closing: "}" }),
          ArrowFunction: cx => cx.baseIndent + cx.unit,
          "TemplateString BlockComment": () => null,
          "Statement Property": /*@__PURE__*/continuedIndent({ except: /^{/ })
      }),
      // 建立 token 和 style 的映射关系
      styleTags({
        // 将 DateTime token 应用 heading 样式
        DateTime: t.heading,
        // typeName 和 strong 的两个特性会同时生效
        Info: [t.typeName, t.strong],
        Warning:[t.comment, t.strong],
        Error: [t.invalid, t.strong],
        Keyword: t.keyword,
        ErrorMsg: t.invalid,
        Type: t.typeName,
        Builtin: t.name,
        Bool: t.bool,
        Null: t.null,
        Number: t.number,
        String: t.string,
        LineComment: t.lineComment,
        BlockComment: t.blockComment
      })
    ]
  }), 
  // languageData: {
  //   commentTokens: { line: "//", block: { open: "/*", close: "*/" } },
  //   autocomplete: ifNotIn(dontComplete, completeFromList(snippets.concat(keywords))),
  //   highlight: gaeaHighlight // 应用高亮配置
  // }
})

// 此方法可以直接应用于 EditorView 或 EditorState 中
export function Gaea() {
  // 使用 LanguageSupport 可以将语言定义和扩展程序绑定在一起，本示例中没有扩展能力，所以没传第二个参数
  return new LanguageSupport(language, [
    language.data.of({
      autocomplete: ifNotIn(dontComplete, completeFromList(snippets.concat(keywords)))
    })
  ])
}
