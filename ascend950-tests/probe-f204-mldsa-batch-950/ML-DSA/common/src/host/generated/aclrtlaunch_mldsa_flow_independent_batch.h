#ifndef HEADER_ACLRTLAUNCH_MLDSA_FLOW_INDEPENDENT_BATCH_H
#define HEADER_ACLRTLAUNCH_MLDSA_FLOW_INDEPENDENT_BATCH_H
#include "acl/acl_base.h"

#ifndef ACLRT_LAUNCH_KERNEL
#define ACLRT_LAUNCH_KERNEL(kernel_func) aclrtlaunch_##kernel_func
#endif

extern "C" uint32_t aclrtlaunch_mldsa_flow_independent_batch(uint32_t numBlocks, aclrtStream stream, void* message, void* context, void* key, void* signature, void* randomness, void* workspace, void* roots, void* status, PqcMldsaFlowTiling* tiling);
#endif
