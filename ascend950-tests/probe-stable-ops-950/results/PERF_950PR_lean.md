# Ascend950PR · probe-stable-ops-950 性能（lean msprof）

**平台**：Ascend950PR_9599 · CANN 9.1  
**Stamp**：`perf-lean-20261105T205059Z` · HiDevLab `hidevlab-npu`  
**口径**（对齐 910B3）：KEM/DSA/SLH 1-launch 主栏 **ΣTD**；DSA/SLH shard 主栏 **T_pipe**；T_io 旁注。满核 AIV40 / Cube20 / DSA-shard16 / SLH-shard35。

**覆盖**：**225/225 PASS**。DSA shard 三态（sign/verify/keygen）跨 launch GM 写均已 `CopyWordsToGm` 修复后重测（`3adcc3de` / `cd5904c7`）。

**TSV**：[`results/perf-lean-20261105T205059Z.tsv`](results/perf-lean-20261105T205059Z.tsv)

## 1. ML-KEM / PKE · MI=1（ΣTD）

| family | route | param | op | N | ΣTD (µs) | T_io (µs) | ops/s | η |
|---|---|---|---|---:|---:|---:|---:|---:|
| kem | aiv | 1024 | kem-decaps | 1 | 1542.6 | 2061.0 | 648 | 1.000 |
| kem | aiv | 1024 | kem-encaps | 1 | 1210.8 | 1707.0 | 826 | 1.000 |
| kem | aiv | 1024 | kem-keygen | 1 | 806.94 | 1256.0 | 1239 | 1.000 |
| kem | aiv | 1024 | pke-decrypt | 1 | 319.47 | 734.00 | 3130 | 1.000 |
| kem | aiv | 1024 | pke-encrypt | 1 | 1173.4 | 1594.0 | 852 | 1.000 |
| kem | aiv | 1024 | pke-keygen | 1 | 742.41 | 1328.0 | 1347 | 1.000 |
| kem | aiv | 512 | kem-decaps | 1 | 722.71 | 1116.0 | 1384 | 1.000 |
| kem | aiv | 512 | kem-encaps | 1 | 533.69 | 910.00 | 1874 | 1.000 |
| kem | aiv | 512 | kem-keygen | 1 | 287.29 | 739.00 | 3481 | 1.000 |
| kem | aiv | 512 | pke-decrypt | 1 | 222.28 | 622.00 | 4499 | 1.000 |
| kem | aiv | 512 | pke-encrypt | 1 | 512.31 | 959.00 | 1952 | 1.000 |
| kem | aiv | 512 | pke-keygen | 1 | 249.87 | 639.00 | 4002 | 1.000 |
| kem | aiv | 768 | kem-decaps | 1 | 1076.0 | 1516.0 | 929 | 1.000 |
| kem | aiv | 768 | kem-encaps | 1 | 835.54 | 1225.0 | 1197 | 1.000 |
| kem | aiv | 768 | kem-keygen | 1 | 505.61 | 1038.0 | 1978 | 1.000 |
| kem | aiv | 768 | pke-decrypt | 1 | 264.08 | 693.00 | 3787 | 1.000 |
| kem | aiv | 768 | pke-encrypt | 1 | 801.87 | 1256.0 | 1247 | 1.000 |
| kem | aiv | 768 | pke-keygen | 1 | 447.73 | 820.00 | 2233 | 1.000 |
| kem | cube | 1024 | kem-decaps | 1 | 995.99 | 1476.0 | 1004 | 1.000 |
| kem | cube | 1024 | kem-encaps | 1 | 626.07 | 1061.0 | 1597 | 1.000 |
| kem | cube | 1024 | kem-keygen | 1 | 691.28 | 1152.0 | 1447 | 1.000 |
| kem | cube | 1024 | pke-decrypt | 1 | 355.34 | 719.00 | 2814 | 1.000 |
| kem | cube | 1024 | pke-encrypt | 1 | 585.60 | 1088.0 | 1708 | 1.000 |
| kem | cube | 1024 | pke-keygen | 1 | 575.49 | 1115.0 | 1738 | 1.000 |
| kem | cube | 512 | kem-decaps | 1 | 489.10 | 1215.0 | 2045 | 1.000 |
| kem | cube | 512 | kem-encaps | 1 | 272.55 | 744.00 | 3669 | 1.000 |
| kem | cube | 512 | kem-keygen | 1 | 258.12 | 746.00 | 3874 | 1.000 |
| kem | cube | 512 | pke-decrypt | 1 | 211.23 | 710.00 | 4734 | 1.000 |
| kem | cube | 512 | pke-encrypt | 1 | 241.38 | 666.00 | 4143 | 1.000 |
| kem | cube | 512 | pke-keygen | 1 | 202.63 | 681.00 | 4935 | 1.000 |
| kem | cube | 768 | kem-decaps | 1 | 713.95 | 1143.0 | 1401 | 1.000 |
| kem | cube | 768 | kem-encaps | 1 | 420.35 | 835.00 | 2379 | 1.000 |
| kem | cube | 768 | kem-keygen | 1 | 435.46 | 963.00 | 2296 | 1.000 |
| kem | cube | 768 | pke-decrypt | 1 | 280.38 | 818.00 | 3567 | 1.000 |
| kem | cube | 768 | pke-encrypt | 1 | 390.93 | 856.00 | 2558 | 1.000 |
| kem | cube | 768 | pke-keygen | 1 | 355.46 | 881.00 | 2813 | 1.000 |

## 2. ML-KEM / PKE · fullchip（ΣTD）

| family | route | param | op | N | ΣTD (µs) | T_io (µs) | ops/s | η |
|---|---|---|---|---:|---:|---:|---:|---:|
| kem | aiv | 1024 | kem-decaps | 40 | 1543.1 | 1897.0 | 25922 | — |
| kem | aiv | 1024 | kem-encaps | 40 | 1215.4 | 1741.0 | 32910 | — |
| kem | aiv | 1024 | kem-keygen | 40 | 812.37 | 1249.0 | 49238 | — |
| kem | aiv | 1024 | pke-decrypt | 40 | 319.55 | 812.00 | 125176 | — |
| kem | aiv | 1024 | pke-encrypt | 40 | 1173.5 | 1659.0 | 34087 | — |
| kem | aiv | 1024 | pke-keygen | 40 | 743.88 | 1933.0 | 53772 | — |
| kem | aiv | 512 | kem-decaps | 40 | 725.49 | 1180.0 | 55135 | — |
| kem | aiv | 512 | kem-encaps | 40 | 537.49 | 965.00 | 74420 | — |
| kem | aiv | 512 | kem-keygen | 40 | 290.15 | 837.00 | 137858 | — |
| kem | aiv | 512 | pke-decrypt | 40 | 221.90 | 593.00 | 180263 | — |
| kem | aiv | 512 | pke-encrypt | 40 | 512.88 | 986.00 | 77991 | — |
| kem | aiv | 512 | pke-keygen | 40 | 249.90 | 652.00 | 160064 | — |
| kem | aiv | 768 | kem-decaps | 40 | 1079.3 | 1499.0 | 37060 | — |
| kem | aiv | 768 | kem-encaps | 40 | 839.26 | 1328.0 | 47661 | — |
| kem | aiv | 768 | kem-keygen | 40 | 509.34 | 987.00 | 78533 | — |
| kem | aiv | 768 | pke-decrypt | 40 | 264.40 | 790.00 | 151288 | — |
| kem | aiv | 768 | pke-encrypt | 40 | 802.85 | 1249.0 | 49823 | — |
| kem | aiv | 768 | pke-keygen | 40 | 448.45 | 881.00 | 89196 | — |
| kem | cube | 1024 | kem-decaps | 20 | 998.53 | 1466.0 | 20030 | — |
| kem | cube | 1024 | kem-encaps | 20 | 626.44 | 1061.0 | 31926 | — |
| kem | cube | 1024 | kem-keygen | 20 | 693.92 | 4798.0 | 28822 | — |
| kem | cube | 1024 | pke-decrypt | 20 | 356.12 | 771.00 | 56160 | — |
| kem | cube | 1024 | pke-encrypt | 20 | 584.70 | 1148.0 | 34206 | — |
| kem | cube | 1024 | pke-keygen | 20 | 573.58 | 1268.0 | 34869 | — |
| kem | cube | 512 | kem-decaps | 20 | 491.81 | 939.00 | 40666 | — |
| kem | cube | 512 | kem-encaps | 20 | 273.53 | 883.00 | 73118 | — |
| kem | cube | 512 | kem-keygen | 20 | 263.98 | 635.00 | 75765 | — |
| kem | cube | 512 | pke-decrypt | 20 | 211.98 | 564.00 | 94347 | — |
| kem | cube | 512 | pke-encrypt | 20 | 242.24 | 771.00 | 82561 | — |
| kem | cube | 512 | pke-keygen | 20 | 201.88 | 571.00 | 99070 | — |
| kem | cube | 768 | kem-decaps | 20 | 715.99 | 1148.0 | 27933 | — |
| kem | cube | 768 | kem-encaps | 20 | 421.88 | 853.00 | 47407 | — |
| kem | cube | 768 | kem-keygen | 20 | 439.08 | 870.00 | 45550 | — |
| kem | cube | 768 | pke-decrypt | 20 | 280.81 | 750.00 | 71223 | — |
| kem | cube | 768 | pke-encrypt | 20 | 392.47 | 859.00 | 50959 | — |
| kem | cube | 768 | pke-keygen | 20 | 355.24 | 727.00 | 56301 | — |

## 3. ML-DSA · MI=1（ΣTD）

| family | route | param | op | N | ΣTD (µs) | T_io (µs) | ops/s | η |
|---|---|---|---|---:|---:|---:|---:|---:|
| dsa | aiv | 44 | keygen | 1 | 848.84 | 1360.0 | 1178 | 1.000 |
| dsa | aiv | 44 | sign | 1 | 3279.0 | 5967.0 | 305 | 1.000 |
| dsa | aiv | 44 | verify | 1 | 1046.8 | 1467.0 | 955 | 1.000 |
| dsa | aiv | 65 | keygen | 1 | 1428.3 | 1917.0 | 700 | 1.000 |
| dsa | aiv | 65 | sign | 1 | 2135.1 | 2613.0 | 468 | 1.000 |
| dsa | aiv | 65 | verify | 1 | 1734.2 | 2214.0 | 577 | 1.000 |
| dsa | aiv | 87 | keygen | 1 | 2456.9 | 2946.0 | 407 | 1.000 |
| dsa | aiv | 87 | sign | 1 | 3202.1 | 3684.0 | 312 | 1.000 |
| dsa | aiv | 87 | verify | 1 | 2618.6 | 3122.0 | 382 | 1.000 |
| dsa | cube | 44 | keygen | 1 | 981.64 | 1403.0 | 1019 | 1.000 |
| dsa | cube | 44 | sign | 1 | 2664.5 | 3087.0 | 375 | 1.000 |
| dsa | cube | 44 | verify | 1 | 855.66 | 1257.0 | 1169 | 1.000 |
| dsa | cube | 65 | keygen | 1 | 1579.4 | 2041.0 | 633 | 1.000 |
| dsa | cube | 65 | sign | 1 | 1608.7 | 2071.0 | 622 | 1.000 |
| dsa | cube | 65 | verify | 1 | 1225.1 | 1686.0 | 816 | 1.000 |
| dsa | cube | 87 | keygen | 1 | 2555.8 | 2981.0 | 391 | 1.000 |
| dsa | cube | 87 | sign | 1 | 2213.6 | 2663.0 | 452 | 1.000 |
| dsa | cube | 87 | verify | 1 | 1548.5 | 2024.0 | 646 | 1.000 |

## 4. ML-DSA · fullchip（ΣTD）

| family | route | param | op | N | ΣTD (µs) | T_io (µs) | ops/s | η |
|---|---|---|---|---:|---:|---:|---:|---:|
| dsa | aiv | 44 | keygen | 40 | 849.19 | 1405.0 | 47104 | — |
| dsa | aiv | 44 | sign | 40 | 3280.4 | 3745.0 | 12194 | — |
| dsa | aiv | 44 | verify | 40 | 1039.6 | 1442.0 | 38476 | — |
| dsa | aiv | 65 | keygen | 40 | 1428.8 | 1894.0 | 27995 | — |
| dsa | aiv | 65 | sign | 40 | 2132.4 | 2577.0 | 18758 | — |
| dsa | aiv | 65 | verify | 40 | 1728.6 | 2183.0 | 23140 | — |
| dsa | aiv | 87 | keygen | 40 | 2457.5 | 2837.0 | 16277 | — |
| dsa | aiv | 87 | sign | 40 | 3197.5 | 3708.0 | 12510 | — |
| dsa | aiv | 87 | verify | 40 | 2613.7 | 3650.0 | 15304 | — |
| dsa | cube | 44 | keygen | 20 | 1043.9 | 1587.0 | 19158 | — |
| dsa | cube | 44 | sign | 20 | 2911.8 | 3759.0 | 6869 | — |
| dsa | cube | 44 | verify | 20 | 933.22 | 1404.0 | 21431 | — |
| dsa | cube | 65 | keygen | 20 | 1645.0 | 2226.0 | 12158 | — |
| dsa | cube | 65 | sign | 20 | 1740.8 | 2234.0 | 11489 | — |
| dsa | cube | 65 | verify | 20 | 1299.3 | 1771.0 | 15392 | — |
| dsa | cube | 87 | keygen | 20 | 2626.1 | 3075.0 | 7616 | — |
| dsa | cube | 87 | sign | 20 | 2345.6 | 3052.0 | 8527 | — |
| dsa | cube | 87 | verify | 20 | 1612.4 | 2093.0 | 12404 | — |

## 5. ML-DSA aiv-ntt-shard（T_pipe @16）

| family | route | param | op | N | T_pipe (µs) | T_io (µs) | ΣTD (µs) | ops/s |
|---|---|---|---|---:|---:|---:|---:|---:|
| dsa-shard | aiv-shard | 44 | keygen | 16 | 628.00 | 659.00 | 239.21 | 25478 |
| dsa-shard | aiv-shard | 44 | sign | 16 | 2558.0 | 2576.0 | 2172.0 | 6255 |
| dsa-shard | aiv-shard | 44 | verify | 16 | 1146.0 | 1165.0 | 729.79 | 13962 |
| dsa-shard | aiv-shard | 65 | keygen | 16 | 808.00 | 842.00 | 329.39 | 19802 |
| dsa-shard | aiv-shard | 65 | sign | 16 | 1854.0 | 1870.0 | 1485.7 | 8630 |
| dsa-shard | aiv-shard | 65 | verify | 16 | 1542.0 | 1559.0 | 1124.8 | 10376 |
| dsa-shard | aiv-shard | 87 | keygen | 16 | 926.00 | 948.00 | 445.71 | 17279 |
| dsa-shard | aiv-shard | 87 | sign | 16 | 2351.0 | 2368.0 | 1965.5 | 6806 |
| dsa-shard | aiv-shard | 87 | verify | 16 | 1988.0 | 2007.0 | 1454.0 | 8048 |

## 6. SLH-DSA · MI=1 1-launch（ΣTD）

| family | route | param | op | N | ΣTD (µs) | T_io (µs) | ops/s | η |
|---|---|---|---|---:|---:|---:|---:|---:|
| slh-sha2 | aiv | 128f | keygen | 1 | 13330.0 | 14734.0 | 75 | 1.000 |
| slh-sha2 | aiv | 128f | sign | 1 | 310973.0 | 311561.0 | 3 | 1.000 |
| slh-sha2 | aiv | 128f | verify | 1 | 19211.0 | 19841.0 | 52 | 1.000 |
| slh-sha2 | aiv | 128s | keygen | 1 | 850376.4 | 852099.0 | 1 | 1.000 |
| slh-sha2 | aiv | 128s | sign | 1 | 6462068.7 | 6462632.0 | 0 | 1.000 |
| slh-sha2 | aiv | 128s | verify | 1 | 6364.1 | 6919.0 | 157 | 1.000 |
| slh-sha2 | aiv | 192f | keygen | 1 | 19929.4 | 20551.0 | 50 | 1.000 |
| slh-sha2 | aiv | 192f | sign | 1 | 522734.9 | 523381.0 | 2 | 1.000 |
| slh-sha2 | aiv | 192f | verify | 1 | 28850.9 | 29429.0 | 35 | 1.000 |
| slh-sha2 | aiv | 192s | keygen | 1 | 1272247.1 | 1274598.0 | 1 | 1.000 |
| slh-sha2 | aiv | 192s | sign | 1 | 11731339.5 | 11728419.0 | 0 | 1.000 |
| slh-sha2 | aiv | 192s | verify | 1 | 10098.2 | 12316.0 | 99 | 1.000 |
| slh-sha2 | aiv | 256f | keygen | 1 | 54065.5 | 54660.0 | 18 | 1.000 |
| slh-sha2 | aiv | 256f | sign | 1 | 1098976.0 | 1100232.0 | 1 | 1.000 |
| slh-sha2 | aiv | 256f | verify | 1 | 30405.6 | 30942.0 | 33 | 1.000 |
| slh-sha2 | aiv | 256s | keygen | 1 | 864693.8 | 865191.0 | 1 | 1.000 |
| slh-sha2 | aiv | 256s | sign | 1 | 10588307.2 | 10597850.0 | 0 | 1.000 |
| slh-sha2 | aiv | 256s | verify | 1 | 15319.4 | 18579.0 | 65 | 1.000 |
| slh-shake | aiv | 128f | keygen | 1 | 15654.5 | 16394.0 | 64 | 1.000 |
| slh-shake | aiv | 128f | sign | 1 | 377339.9 | 378057.0 | 3 | 1.000 |
| slh-shake | aiv | 128f | verify | 1 | 24928.4 | 25446.0 | 40 | 1.000 |
| slh-shake | aiv | 128s | keygen | 1 | 1003519.1 | 1003278.0 | 1 | 1.000 |
| slh-shake | aiv | 128s | sign | 1 | 7733776.5 | 7735984.0 | 0 | 1.000 |
| slh-shake | aiv | 128s | verify | 1 | 8821.9 | 9389.0 | 113 | 1.000 |
| slh-shake | aiv | 192f | keygen | 1 | 27834.6 | 28575.0 | 36 | 1.000 |
| slh-shake | aiv | 192f | sign | 1 | 719664.5 | 720325.0 | 1 | 1.000 |
| slh-shake | aiv | 192f | verify | 1 | 40129.9 | 40761.0 | 25 | 1.000 |
| slh-shake | aiv | 192s | keygen | 1 | 1767111.0 | 1768634.0 | 1 | 1.000 |
| slh-shake | aiv | 192s | sign | 1 | 16096711.4 | 16097649.0 | 0 | 1.000 |
| slh-shake | aiv | 192s | verify | 1 | 13511.9 | 14062.0 | 74 | 1.000 |
| slh-shake | aiv | 256f | keygen | 1 | 78186.7 | 78729.0 | 13 | 1.000 |
| slh-shake | aiv | 256f | sign | 1 | 1570634.4 | 1571407.0 | 1 | 1.000 |
| slh-shake | aiv | 256f | verify | 1 | 42796.1 | 43291.0 | 23 | 1.000 |
| slh-shake | aiv | 256s | keygen | 1 | 1250497.1 | 1251243.0 | 1 | 1.000 |
| slh-shake | aiv | 256s | sign | 1 | 14864276.5 | 14865306.0 | 0 | 1.000 |
| slh-shake | aiv | 256s | verify | 1 | 21207.3 | 21747.0 | 47 | 1.000 |

## 7. SLH-DSA · fullchip 1-launch（ΣTD）

| family | route | param | op | N | ΣTD (µs) | T_io (µs) | ops/s | η |
|---|---|---|---|---:|---:|---:|---:|---:|
| slh-sha2 | aiv | 128f | keygen | 40 | 13340.6 | 14852.0 | 2998 | — |
| slh-sha2 | aiv | 128f | sign | 40 | 311157.4 | 319415.0 | 129 | — |
| slh-sha2 | aiv | 128f | verify | 40 | 19949.0 | 20956.0 | 2005 | — |
| slh-sha2 | aiv | 128s | keygen | 40 | 851172.1 | 853902.0 | 47 | — |
| slh-sha2 | aiv | 128s | sign | 40 | 6468361.8 | 6470332.0 | 6 | — |
| slh-sha2 | aiv | 128s | verify | 40 | 7183.5 | 8309.0 | 5568 | — |
| slh-sha2 | aiv | 192f | keygen | 40 | 19943.9 | 21478.0 | 2006 | — |
| slh-sha2 | aiv | 192f | sign | 40 | 523325.4 | 525248.0 | 76 | — |
| slh-sha2 | aiv | 192f | verify | 40 | 29860.4 | 30865.0 | 1340 | — |
| slh-sha2 | aiv | 192s | keygen | 40 | 1273200.9 | 1276452.0 | 31 | — |
| slh-sha2 | aiv | 192s | sign | 40 | 11742790.1 | 11741231.0 | 3 | — |
| slh-sha2 | aiv | 192s | verify | 40 | 10624.4 | 11658.0 | 3765 | — |
| slh-sha2 | aiv | 256f | keygen | 40 | 54116.6 | 55658.0 | 739 | — |
| slh-sha2 | aiv | 256f | sign | 40 | 1100472.5 | 1102646.0 | 36 | — |
| slh-sha2 | aiv | 256f | verify | 40 | 32045.2 | 33151.0 | 1248 | — |
| slh-sha2 | aiv | 256s | keygen | 40 | 865347.9 | 866983.0 | 46 | — |
| slh-sha2 | aiv | 256s | sign | 40 | 10606667.9 | 10604106.0 | 4 | — |
| slh-sha2 | aiv | 256s | verify | 40 | 16259.5 | 17198.0 | 2460 | — |
| slh-shake | aiv | 128f | keygen | 40 | 15673.6 | 17105.0 | 2552 | — |
| slh-shake | aiv | 128f | sign | 40 | 377746.8 | 379450.0 | 106 | — |
| slh-shake | aiv | 128f | verify | 40 | 27266.9 | 28239.0 | 1467 | — |
| slh-shake | aiv | 128s | keygen | 40 | 1004426.1 | 1005474.0 | 40 | — |
| slh-shake | aiv | 128s | sign | 40 | 7741666.7 | 7743962.0 | 5 | — |
| slh-shake | aiv | 128s | verify | 40 | 9601.9 | 10674.0 | 4166 | — |
| slh-shake | aiv | 192f | keygen | 40 | 27855.3 | 29309.0 | 1436 | — |
| slh-shake | aiv | 192f | sign | 40 | 720252.7 | 727858.0 | 56 | — |
| slh-shake | aiv | 192f | verify | 40 | 40997.3 | 42060.0 | 976 | — |
| slh-shake | aiv | 192s | keygen | 40 | 1768550.6 | 1770768.0 | 23 | — |
| slh-shake | aiv | 192s | sign | 40 | 16109113.6 | 16113994.0 | 2 | — |
| slh-shake | aiv | 192s | verify | 40 | 14664.1 | 15728.0 | 2728 | — |
| slh-shake | aiv | 256f | keygen | 40 | 78267.3 | 79835.0 | 511 | — |
| slh-shake | aiv | 256f | sign | 40 | 1572740.2 | 1574485.0 | 25 | — |
| slh-shake | aiv | 256f | verify | 40 | 45019.5 | 46040.0 | 889 | — |
| slh-shake | aiv | 256s | keygen | 40 | 1251605.7 | 1253235.0 | 32 | — |
| slh-shake | aiv | 256s | sign | 40 | 14875820.2 | 14879256.0 | 3 | — |
| slh-shake | aiv | 256s | verify | 40 | 22211.4 | 23217.0 | 1801 | — |

## 8. SLH-DSA SHARD+图（T_pipe @35）

| family | route | param | op | N | T_pipe (µs) | T_io (µs) | ΣTD (µs) | ops/s |
|---|---|---|---|---:|---:|---:|---:|---:|
| dsa-shard | aiv-shard | 44 | keygen | 16 | 628.00 | 659.00 | 239.21 | 25478 |
| dsa-shard | aiv-shard | 44 | sign | 16 | 2558.0 | 2576.0 | 2172.0 | 6255 |
| dsa-shard | aiv-shard | 44 | verify | 16 | 1146.0 | 1165.0 | 729.79 | 13962 |
| dsa-shard | aiv-shard | 65 | keygen | 16 | 808.00 | 842.00 | 329.39 | 19802 |
| dsa-shard | aiv-shard | 65 | sign | 16 | 1854.0 | 1870.0 | 1485.7 | 8630 |
| dsa-shard | aiv-shard | 65 | verify | 16 | 1542.0 | 1559.0 | 1124.8 | 10376 |
| dsa-shard | aiv-shard | 87 | keygen | 16 | 926.00 | 948.00 | 445.71 | 17279 |
| dsa-shard | aiv-shard | 87 | sign | 16 | 2351.0 | 2368.0 | 1965.5 | 6806 |
| dsa-shard | aiv-shard | 87 | verify | 16 | 1988.0 | 2007.0 | 1454.0 | 8048 |
| slh-sha2-shard | aiv | 128f | keygen | 35 | 1834.0 | 1866.0 | — | 19084 |
| slh-sha2-shard | aiv | 128f | sign | 35 | 68808.0 | 68841.0 | — | 509 |
| slh-sha2-shard | aiv | 128f | verify | 35 | 20550.0 | 21029.0 | 19944.5 | 1703 |
| slh-sha2-shard | aiv | 128s | keygen | 35 | 43804.0 | 43835.0 | — | 799 |
| slh-sha2-shard | aiv | 128s | sign | 35 | 812643.0 | 812691.0 | — | 43 |
| slh-sha2-shard | aiv | 128s | verify | 35 | 7745.0 | 8232.0 | 7179.6 | 4519 |
| slh-sha2-shard | aiv | 192f | keygen | 35 | 2372.0 | 2403.0 | — | 14755 |
| slh-sha2-shard | aiv | 192f | sign | 35 | 171588.0 | 171629.0 | — | 204 |
| slh-sha2-shard | aiv | 192f | verify | 35 | 30017.0 | 30498.0 | 29550.2 | 1166 |
| slh-sha2-shard | aiv | 192s | keygen | 35 | 84152.0 | 84193.0 | — | 416 |
| slh-sha2-shard | aiv | 192s | sign | 35 | 3405874.0 | 3405931.0 | — | 10 |
| slh-sha2-shard | aiv | 192s | verify | 35 | 11463.0 | 11955.0 | 10625.5 | 3053 |
| slh-sha2-shard | aiv | 256f | keygen | 35 | 4885.0 | 4917.0 | — | 7165 |
| slh-sha2-shard | aiv | 256f | sign | 35 | 295838.0 | 295878.0 | — | 118 |
| slh-sha2-shard | aiv | 256f | verify | 35 | 32537.0 | 33036.0 | 32046.3 | 1076 |
| slh-sha2-shard | aiv | 256s | keygen | 35 | 54915.0 | 54948.0 | — | 637 |
| slh-sha2-shard | aiv | 256s | sign | 35 | 4154811.0 | 4154874.0 | — | 8 |
| slh-sha2-shard | aiv | 256s | verify | 35 | 16820.0 | 17302.0 | 16268.2 | 2081 |
| slh-shake-shard | aiv | 128f | keygen | 35 | 1767.0 | 1799.0 | — | 19808 |
| slh-shake-shard | aiv | 128f | sign | 35 | 102247.0 | 102285.0 | — | 342 |
| slh-shake-shard | aiv | 128f | verify | 35 | 27750.0 | 28228.0 | 27268.7 | 1261 |
| slh-shake-shard | aiv | 128s | keygen | 35 | 48286.0 | 48317.0 | — | 725 |
| slh-shake-shard | aiv | 128s | sign | 35 | 1039935.0 | 1039987.0 | — | 34 |
| slh-shake-shard | aiv | 128s | verify | 35 | 11809.0 | 12282.0 | 9361.3 | 2964 |
| slh-shake-shard | aiv | 192f | keygen | 35 | 2692.0 | 2722.0 | — | 13001 |
| slh-shake-shard | aiv | 192f | sign | 35 | 215649.0 | 215690.0 | — | 162 |
| slh-shake-shard | aiv | 192f | verify | 35 | 41471.0 | 41933.0 | 41001.1 | 844 |
| slh-shake-shard | aiv | 192s | keygen | 35 | 102169.0 | 102203.0 | — | 343 |
| slh-shake-shard | aiv | 192s | sign | 35 | 4288699.0 | 4288766.0 | — | 8 |
| slh-shake-shard | aiv | 192s | verify | 35 | 15217.0 | 15680.0 | 14663.6 | 2300 |
| slh-shake-shard | aiv | 256f | keygen | 35 | 5227.0 | 5257.0 | — | 6696 |
| slh-shake-shard | aiv | 256f | sign | 35 | 390656.0 | 390703.0 | — | 90 |
| slh-shake-shard | aiv | 256f | verify | 35 | 49774.0 | 50254.0 | 45013.6 | 703 |
| slh-shake-shard | aiv | 256s | keygen | 35 | 63013.0 | 63047.0 | — | 555 |
| slh-shake-shard | aiv | 256s | sign | 35 | 5404271.0 | 5404337.0 | — | 6 |
| slh-shake-shard | aiv | 256s | verify | 35 | 22696.0 | 23168.0 | 22210.9 | 1542 |

## 950 跨 launch GM 可见性

| 路径 | 症状 | 状态 |
|---|---|---|
| DSA sign a-shard | Body 拒签死循环挂起 | 已修 `3adcc3de` |
| DSA verify a-shard | 跑完但 false-reject（ok mismatch） | 已修 `cd5904c7`；lean 已重测 |
| DSA keygen POLY shard | 跑完但 pk/sk mismatch | 已修 `cd5904c7`；lean 已重测 |
| KEM/DSA/SLH 1-launch | 无跨 launch 落盘 | 低风险（另有 Host D2H 标量写类，cube/SLH 已修） |
| SLH SHARD+图 | Host 改 phase + 既有 DataCopy | lean 绿；未见同类标量跨 launch 落盘 |

