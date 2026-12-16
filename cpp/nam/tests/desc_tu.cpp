// One shipped model descriptor per translation unit. Compiled with -DMODEL_HDR="<header>" -DMODEL_NS=<ns>
// -DMODEL_ID=<unique id>. Only the model header (and its NamA2Core.h) is included here, never NamEngine.h.
#include MODEL_HDR
#define NE_CAT2(a, b) a##b
#define NE_CAT(a, b) NE_CAT2(a, b)
namespace namforge {
const ModelDesc* NE_CAT(ne_desc_, MODEL_ID)() { return &models::MODEL_NS::kDesc; }
}
