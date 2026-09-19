/**
 * EN01-kem256-ntt-port · 设备侧调试宏
 * 迁入来源：thirdparty/cann-ntt-author-merged_dsa/basic.hpp
 */
#ifndef __BASIC_HPP_
#define __BASIC_HPP_

/**
 * 【注释补强 · 2026-09-19】 stable 交付副本
 * 路径：examples/stable/ml-kem/ml-kem-768/cube-ntt/stable-fips203-mlkem-pke-encrypt-cube-ntt-k3/basic.hpp
 * 角色：ML-KEM-768 PKE Encrypt（FIPS 203 Alg.14） · 路线 cube-ntt（k=3，η1=2）。
 * I/O 字节（FIPS 203）：ek_pke=1184 dk_pke=1152 ek_kem=1184 dk_kem=2400 c=1088。
 * 自包含：仅本目录 + library/shared + scripts/ CANN 壳；禁引用 incubating/graph-tests/其它 exp。
 * 注释约定：函数头与体内分段须保持可读中文（I/O、形状、同步点、禁 GATE/SoftSync/Host mid-sync）。
 */
#include "kernel_operator.h"

using AscendC::LocalTensor;

using t32 = AscendC::LocalTensor<int32_t>;

#ifdef ASCENDC_CPU_DEBUG
#define __print_tensor_short(x, len, line) \
{\
	AscendC::printf("[%ld]\033[1;32mtensor[%s] \033[0mlen = %d, %s:%d\n", AscendC::GetBlockIdx(), #x, len, __FILE__, __LINE__);\
	for(uint32_t i=0; i<(uint32_t)len; i++) {\
		AscendC::printf("%4d ", x.GetValue(i));\
		if((i + 1) % line == 0) AscendC::printf("\n");\
	}\
	AscendC::printf("\n");\
}
#define __print_vector(x, len) \
{\
	AscendC::printf("\033[1;32mvector[%s] %s:%d\033[0m\n", #x, __FILE__, __LINE__);\
	for(uint32_t i=0; i<(uint32_t)len; i++) {\
		AscendC::printf("%11d ", x[i]);\
		if(i%8==7) AscendC::printf("\n");\
	}\
	AscendC::printf("\n");\
}
#define __check_diff_vec(x, y, len) \
{\
	int32_t __check_diff_num = 0;\
	auto __check_diff_x = x[0]; auto __check_diff_y = y[0];\
	int32_t __check_diff_line = -1;\
	for(int32_t i=0; i<len; i++) {\
		if(x[i] != y[i]) {\
			if(__check_diff_num++ == 0) {__check_diff_x=x[i]; __check_diff_y=y[i];__check_diff_line=i;}\
		}\
	}\
	if (__check_diff_num == 0) /*AscendC::printf("\033[1;92mNo diff between %s and %s\033[0m %s:%d\n", #x, #y, __FILE__, __LINE__)*/ ;\
	else {AscendC::printf("[%ld]\033[1;31m%d diff between %s and %s(%d), earliest = (%8lx, %8lx at %d)\033[0m %s:%d\n",AscendC::GetBlockIdx(), __check_diff_num, #x, #y, len, __check_diff_x,__check_diff_y,__check_diff_line, __FILE__, __LINE__);}\
}
#define __check_diff_catch(x, y, len, _catch) \
{\
	int32_t __check_diff_num = 0;\
	auto __check_diff_x = x.GetValue(0); auto __check_diff_y = y[0];\
	int32_t __check_diff_line = -1;\
	for(int32_t i=0; i<len; i++) {\
		if(x.GetValue(i) != y[i]) {\
			if(__check_diff_num++ == 0) {__check_diff_x=x.GetValue(i); __check_diff_y=y[i];__check_diff_line=i;}\
		}\
	}\
	if (__check_diff_num == 0) /*AscendC::printf("\033[1;92mNo diff between %s and %s\033[0m %s:%d\n", #x, #y, __FILE__, __LINE__)*/ ;\
	else {AscendC::printf("[%ld]\033[1;31m%d diff between %s and %s(%d), earliest = (%lx, %lx at %d)\033[0m %s:%d\n",AscendC::GetBlockIdx(), __check_diff_num, #x, #y, len, __check_diff_x,__check_diff_y,__check_diff_line, __FILE__, __LINE__);\
		{_catch;}}\
}

#define __check_diff(x, y, len) __check_diff_catch(x, y, len, {(void)0;})

#define __check_diff_t64_catch(x, y, len, _catch) \
{\
	int32_t __check_diff_num = 0;\
	int64_t __check_diff_x = x.concat(0),  __check_diff_y = y[0];\
	int32_t __check_diff_line = -1;\
	for(int32_t i=0; i<len; i++) {\
		if(x.concat(i) != y[i]) {\
			if(__check_diff_num++ == 0) {__check_diff_x=x.concat(i); __check_diff_y=y[i];__check_diff_line=i;}\
		}\
	}\
	if (__check_diff_num == 0) AscendC::printf("\033[1;92mNo diff between %s and %s\033[0m %s:%d\n", #x, #y, __FILE__, __LINE__) ;\
	else {AscendC::printf("\033[1;31m%d diff between %s and %s, earliest = (%lx, %lx at %d)\033[0m %s:%d\n", __check_diff_num, #x, #y,__check_diff_x,__check_diff_y,__check_diff_line, __FILE__, __LINE__);\
		{_catch;}}\
}
#define __check_diff_t64(x, y, len) __check_diff_t64_catch(x, y, len, {(void)0;})

#define __assertion_fail(msg, ...) \
    {AscendC::printf("[%ld]\033[1;31mFAIL: ", AscendC::GetBlockIdx());\
	AscendC::printf(msg, ##__VA_ARGS__);\
	AscendC::printf("\033[0m %s:%d\n", __FILE__, __LINE__);}

#define __assertion_info(msg, ...) \
    {AscendC::printf("[%ld]\033[1;92mINFO: ", AscendC::GetBlockIdx());\
	AscendC::printf(msg, ##__VA_ARGS__);\
	AscendC::printf("\033[0m %s:%d\n", __FILE__, __LINE__);}

#else

#define __print_tensor_short(x, len, line)
#define __print_vector(x, len)
#define __check_diff_catch(x, y, len, _catch)
#define __check_diff(x, y, len)
#define __check_diff_t64_catch(x, y, len, _catch) 
#define __check_diff_t64(x, y, len)
#define __assertion_fail(msg, ...)
#define __assertion_info(msg, ...)

#endif

#endif