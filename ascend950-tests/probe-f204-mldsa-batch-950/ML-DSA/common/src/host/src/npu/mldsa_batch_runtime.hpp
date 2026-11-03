/**
 * ML-DSA 批处理 Host 运行时类声明（PqcMldsaBatchRuntime）。
 * 见同名 .cpp：Run / Metrics / 资源释放；正式测吞吐走 Host 墙钟而非仅 device_us。
 */
#pragma once
#include "pqc/mldsa_npu.h"
#include "pqc/tiling.hpp"
#include <acl/acl.h>
#include <mutex>
#include <string>
#ifdef PQC_MLDSA_VERIFY_CUBE_AVAILABLE
#include "cube_small_runtime.hpp"
#endif

class PqcMldsaBatchRuntime {
    std::mutex mutex_;
    aclrtStream stream_ = nullptr;
    aclrtEvent begin_ = nullptr, end_ = nullptr;
    uint8_t* host_ = nullptr;
    void *device_ = nullptr, *workspace_ = nullptr;
    size_t capacity_ = 0, workspaceCapacity_ = 0;
    PqcMldsaFlowTiling* tiling_ = nullptr;
    PqcMldsaFlowTiling* matrixTiling_ = nullptr;
    double deviceUs_ = 0;
    int aivs_ = 0;
    int physicalAivs_ = 0;
    std::string error_;
#ifdef PQC_MLDSA_VERIFY_CUBE_AVAILABLE
    pqc_cube_small::Runtime verifyCube_;
    void* verifyDense_ = nullptr;
    size_t verifyCapacity_ = 0;
#endif
    bool Check(aclError code, const char* action);
    void Release();

public:
    void Clear();
    int Run(aclrtContext context,
            void* roots,
            int cores,
            PqcMldsaFlowTiling shape,
            pqc_mldsa_batch_operation_t operation,
            pqc_mldsa_npu_batch_item_t* items,
            size_t count);
    int Metrics(double* us, int* cores);
    const char* Error() const {
        return error_.c_str();
    }
};
