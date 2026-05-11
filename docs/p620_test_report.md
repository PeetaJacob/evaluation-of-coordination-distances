# ITU-R P.620 协调区预测软件测试报告

## 1. 测试环境

### 1.1 操作系统

| 项目 | 值 |
| --- | --- |
| 操作系统 | Microsoft Windows |
| 版本 | `10.0.26200.8328` |

说明：

- 操作系统版本通过 `cmd /c ver` 获取。
- 由于当前终端权限限制，未获取到更完整的 WMI/CIM 操作系统描述字段。

### 1.2 编译器

| 项目 | 值 |
| --- | --- |
| 编译器 | `g++.exe (x86_64-win32-seh-rev0, Built by MinGW-Builds project)` |
| 版本 | `15.2.0` |

### 1.3 CMake 版本

| 项目 | 值 |
| --- | --- |
| CMake | `4.3.2` |

### 1.4 CPU

| 项目 | 值 |
| --- | --- |
| 处理器标识 | `Intel64 Family 6 Model 165 Stepping 3, GenuineIntel` |
| 逻辑处理器数 | `12` |

说明：

- CPU 信息通过环境变量获取。
- 由于当前环境对 `Get-CimInstance` 和 `systeminfo` 的部分访问存在权限限制，未记录处理器商品名字符串。

### 1.5 构建与测试方式

| 项目 | 值 |
| --- | --- |
| 构建系统 | CMake + MinGW Makefiles |
| 单元测试框架 | GoogleTest |
| 测试命令 | `ctest --test-dir build_mingw --output-on-failure` |

## 2. 测试目的

本次测试的目的如下：

- 验证 ITU-R P.620 各频段传播模型实现的可执行性与可重复性。
- 验证 `100 MHz ~ 105 GHz` 协调区预测软件的核心计算链路是否完整。
- 验证低频段、中频段、毫米波段以及雨散射模型的公式实现与迭代终止逻辑。
- 验证 GIS、协调区 polygon 和 GeoJSON 导出功能的工程可用性。
- 验证极端时间百分比、极端频率及非法参数输入下的保护行为。

## 3. 测试项目

### 3.1 自动化测试项目

本次实际执行的测试程序如下：

| 测试程序 | 测试对象 |
| --- | --- |
| `p620_mode1_low_band_tests` | `100 MHz ~ 790 MHz` mode (1) |
| `p620_mode1_tests` | `790 MHz ~ 60 GHz` mode (1) |
| `p620_mode1_60_to_105_tests` | `60 GHz ~ 105 GHz` mode (1) |
| `p620_mode2_tests` | rain scatter mode (2) |
| `p620_gis_tests` | GIS 路径分析 |
| `p620_coordination_contour_tests` | 协调区轮廓与 GeoJSON |
| `p620_itu_recommendation_data_tests` | P.836/P.837/P.838/P.839 数据接口 |

### 3.2 分频段测试分类

#### 3.2.1 低频段测试

频段范围：

- `100 MHz ~ 790 MHz`

测试内容：

- `L1`、`L2`、`L_bl`、`L_bs` 公式计算
- inland / cold sea / warm sea 分类
- land/sea 混合路径插值
- 阈值终止与 `dmax1` 终止

#### 3.2.2 中频段测试

频段范围：

- `790 MHz ~ 60 GHz`

测试内容：

- 公式 `(20)~(41)` 预计算与逐步迭代
- `L3`、`L4`、`L5`、`L6` 显式区分
- `1 km` 迭代步长验证
- 高频端与低频端边界频率测试
- 极端时间百分比测试

#### 3.2.3 毫米波测试

频段范围：

- `60 GHz ~ 105 GHz`

测试内容：

- 公式 `(43)~(49)` 计算
- 大气吸收系数 `gamma_om`、`gamma_wm`、`gamma_gm`
- 主轮廓与辅助轮廓终止逻辑
- 极端时间百分比测试

#### 3.2.4 雨散射测试

频段范围：

- `1 GHz ~ 40.5 GHz`

测试内容：

- 公式 `(52)~(77)` 代表性算例验证
- `R_p2`、`gamma_R`、`h_R`、`epsilon`、`G_T` 的联合作用
- 主轮廓终止判据
- 辅助轮廓多方位角支持

#### 3.2.5 极端参数测试

测试内容：

- 最低适用频率
- 最高适用频率
- `p -> 0.001%`
- `p -> 50%`
- 非法参数拒绝

## 4. 测试数据

### 4.1 低频段测试数据

| 项目 | 值 |
| --- | --- |
| 模型 | low-band propagation mode (1) |
| 频率 | `0.4 GHz` |
| 时间百分比 | `10 %` |
| 起始距离 `dmin` | `10 km` |
| 最大距离 `dmax1` | `30 km` |
| 步长 `s` | `1 km` |
| climate zone | inland |
| rain rate | 不适用 |
| `d_lm` | 不适用 |
| `d_tm` | `50 km` 路径段背景，终止点等效 `12 km` |
| required loss `Lb_p1` | `161 dB` |
| `A_h` | `15 dB` |

说明：

- 低频段测试数据来自 `p620_propagation_mode_1_low_band_tests.cpp` 与实测探针程序。
- climate zone 使用显式路径分类枚举，不采用模糊字符串。

### 4.2 中频段测试数据

| 项目 | 值 |
| --- | --- |
| 模型 | propagation mode (1), Attachment 2 Section 3 |
| 频率 | `6.0 GHz` |
| 时间百分比 | `0.1 %` |
| 起始距离 `dmin` | `10 km` |
| 最大距离 `dmax1` | `20 km` |
| 步长 | `1 km` |
| climate zone | 未显式分区；通过 `d_c`、`d_lm`、`d_tm` 与水汽剖面体现 |
| rain rate | 不适用 |
| `d_lm` | `4.0 km` |
| `d_tm` | `2.0 km` |
| `d_c` | `5.0 km` |
| `rho_0` | `7.0 g/m^3` |
| `rho_dmin` | `6.0 g/m^3` |
| `rho_i` | `6.0 g/m^3` |
| `theta_h` | `1.0 degree` |
| required loss `Lb_p1` | `150 dB` |

### 4.3 毫米波测试数据

| 项目 | 值 |
| --- | --- |
| 模型 | propagation mode (1), Attachment 2 Section 4 |
| 频率 | `60.0 GHz` |
| 时间百分比 | `0.1 %` |
| 起始距离 `dmin` | `10 km` |
| 最大距离 `dmax1` | `20 km` |
| 步长 | `1 km` |
| climate zone | 不适用 |
| rain rate | 不适用 |
| `d_lm` | 不适用 |
| `d_tm` | 不适用 |
| `A_h` | `5 dB` |
| required loss `Lb_p` | `158.8 dB` |
| required loss `Lbq_p` | `163.2 dB` |

### 4.4 雨散射测试数据

| 项目 | 值 |
| --- | --- |
| 模型 | hydrometeor scatter mode (2) |
| 频率 | `18.0 GHz` |
| 时间百分比 | `0.01 %` |
| 起始距离 `dmin` | `55 km` |
| 最大距离 `dmax2` | `360 km` |
| 步长 | `1 km` |
| climate zone | 不直接建模，雨散射条件由雨参数体现 |
| rain rate `R_p2` | `5.0 mm/h` |
| `gamma_R` | `0.85 dB/km` |
| `h_R` | `4.5 km` |
| `rho` | `7.5 g/m^3` |
| `epsilon` | `12.0 degree` |
| `epsilon_s` | `12.0 degree` |
| antenna gain `G_T` | `42 dB` |
| required loss `Lb_p2` | `185 dB` |
| `d_lm` / `d_tm` | 不适用 |

### 4.5 极端参数测试数据

| 类别 | 数据 |
| --- | --- |
| 低频边界 | `f = 0.1 GHz`, `f = 0.79 GHz` |
| 中频边界 | `f = 0.79 GHz`, `f = 60 GHz` |
| 毫米波边界 | `f = 60 GHz`, `f = 105 GHz` |
| 雨散射边界 | `f = 1 GHz`, `f = 40 GHz` |
| 最小时间百分比 | `0.001 %` |
| 最大时间百分比 | `50 %` 或 `10 %`，依模型适用范围 |
| 非法参数 | 频率越界、时间百分比越界、空 profile、空 GIS provider、非正距离、非正步长 |

## 5. 输出结果

### 5.1 自动化测试总体结果

执行命令：

```text
ctest --test-dir build_mingw --output-on-failure
```

实际结果：

| 指标 | 结果 |
| --- | --- |
| 测试程序数量 | `7` |
| 通过数量 | `7` |
| 失败数量 | `0` |
| 总体结论 | `100% tests passed` |
| 总耗时 | `0.15 s` |

### 5.2 低频段输出结果

实测输出：

| 项目 | 值 |
| --- | --- |
| coordination distance `d1` | `12 km` |
| propagation loss `L1` | `146 dB` |
| final propagation loss `L2` | `146.041 dB` |
| mode (1) 结果 | 阈值满足，未达到 `dmax1` |
| mode (2) 结果 | 不适用 |

### 5.3 中频段输出结果

实测输出：

| 项目 | 值 |
| --- | --- |
| coordination distance `d1` | `10 km` |
| `L3` | `10.7125 dB` |
| `L4` | `1.99298 dB` |
| `L5` | `25.3388 dB` |
| `L6` | `20.713 dB` |
| propagation loss | `L5` 与 `L6` 均超过门限 |
| mode (1) 结果 | 条件满足，首个迭代点终止 |
| mode (2) 结果 | 不适用 |

### 5.4 毫米波输出结果

实测输出：

| 项目 | 值 |
| --- | --- |
| coordination distance `d1` | `11 km` |
| propagation loss `L9` | `26.523 dB` |
| `gamma_gm` | `0.943324 dB/km` |
| mode (1) 结果 | 主轮廓在第二个迭代距离点满足条件 |
| mode (2) 结果 | 不适用 |

### 5.5 雨散射输出结果

实测输出：

| 项目 | 值 |
| --- | --- |
| coordination distance `d_r` | `360 km` |
| `d_e` | `35.5116 km` |
| propagation loss `L_r` | `182.508 dB` |
| mode (1) 结果 | 不适用 |
| mode (2) 结果 | `terminated_by_L_r = true`, `terminated_by_dmin = false` |

说明：

- 当前主轮廓求解从 `dmax2` 向近距离回推。
- 在该组参数下，最外层搜索点已满足 `L_r < Lb_p2`，因此结果保留为 `360 km`。

### 5.6 系统级输出结果

系统级测试结论如下：

| 模块 | 输出结果 |
| --- | --- |
| GIS | `d_c`、`d_lm`、`d_tm`、terrain shielding 可正常输出 |
| 协调区轮廓 | `0°~359°` 全方位样点可生成 |
| polygon | 外环闭合，支持跨反经线连续处理 |
| GeoJSON | 输出为合法 `FeatureCollection` + `Polygon` |

## 6. 结果分析

### 6.1 是否符合物理规律

测试结果与当前实现对应的物理趋势一致，主要体现在：

- 协调距离由 required loss、频率、路径类别和气象参数共同控制。
- 低频段路径损耗随距离增加缓慢增长，适合采用基于 `L1` 与 `L2` 的阈值终止。
- 中频段中 `L5` 与 `L6` 分别对应导波和对流层散射判据，二者均满足时才终止，符合双判据设计。
- 毫米波段中吸收项直接进入 `L9`，表现出明显的大气吸收主导特征。

### 6.2 高频吸收现象

毫米波测试中：

- `f = 60 GHz`
- `gamma_gm = 0.943324 dB/km`

该结果表明：

- 高频段大气吸收已经显著进入路径损耗主项。
- 相比中频段，单位距离损耗增大，协调距离更容易在较短距离内达到门限。
- 该趋势与 `60 GHz` 附近氧吸收增强的工程认知一致。

### 6.3 雨散射影响

雨散射测试中：

- `R_p2 = 5.0 mm/h`
- `gamma_R = 0.85 dB/km`
- `f = 18 GHz`
- 输出 `L_r = 182.508 dB`

分析如下：

- 雨率和雨衰减比衰减直接影响 `Gamma_1`、`Gamma_2`、`A_g` 以及最终 `L_r`。
- 在本组参数下，主轮廓在最远搜索点即满足损耗判据，说明当前门限 `Lb_p2 = 185 dB` 对应的协调范围较大。
- 该现象说明在雨散射模型中，传播损耗、天线增益和 required loss 的相对关系对协调距离敏感。

### 6.4 海陆差异

低频段测试中已覆盖：

- inland
- cold sea
- warm sea
- land/sea 插值

分析如下：

- `cold sea` 与 `warm sea` 的 `L_bs` 计算公式不同，输出结果可区分。
- 混合路径使用公式 `(18)` 在 `L_bl` 与 `L_bs` 间插值，结果位于二者之间。
- 这表明系统已具备体现海陆差异的基础工程能力。

### 6.5 `d_lm` / `d_tm` 影响

中频段实现中，`d_lm` 与 `d_tm` 通过公式 `(33)~(37)` 影响：

- `tau`
- `mu1`
- `mu2`
- `mu4`
- `beta`
- `Gamma`
- `L5`

因此：

- `d_lm` 与 `d_tm` 并非仅为地理统计量，而是直接进入中频段协调距离判定链路。
- GIS 模块输出精度会直接影响 mode (1) 结果。

## 7. 异常情况测试

### 7.1 极低频率

已测试：

- low-band `f = 0.1 GHz`

结果：

- 计算过程保持有限值。
- 未出现 `log(0)`、除零或非有限数值异常。

### 7.2 极高频率

已测试：

- middle-band 上界 `f = 60 GHz`
- millimetre-wave 上界 `f = 105 GHz`
- rain scatter 高频边界 `f = 40 GHz`

结果：

- 所有边界测试均返回有限值。
- 毫米波段吸收项明显增强。
- 未出现指数溢出或非法对数输入。

### 7.3 `p -> 0.001%`

已测试：

- 中频段 `p1 = 0.001%`
- 毫米波 `p = 0.001%`
- 雨散射 `p2 = 0.001%`

结果：

- 所有模型均可正常执行。
- 说明极小时间百分比下对数项和幂函数项具备基本数值稳定性。

### 7.4 非法参数

当前实现已覆盖的非法参数保护包括：

- 频率越界
- 时间百分比越界
- 非正步长
- 非法距离上界
- 空 `profile`
- 空 `ElevationProvider`
- 空 `SurfaceClassifier`
- 辅助轮廓缺失 `antenna_pattern`
- 非法角度导致 `cot(epsilon)` 数值不稳定

预期行为：

- 抛出 `std::invalid_argument`
- 剖面访问越界时抛出 `std::out_of_range`

### 7.5 GIS 数据缺失

当前 GIS 模块不绑定外部文件，缺失情形主要表现为 provider 缺失或 repository 无数据。

结果：

- 对象构造期即可发现空 provider。
- gridded data 未注册时由 repository 显式抛出 `std::out_of_range`。

## 8. 结论

本次测试基于当前工程实际代码、GoogleTest 自动化测试集和附加探针程序完成，结论如下：

1. 当前 ITU-R P.620 协调区预测软件在 `100 MHz ~ 105 GHz` 范围内已形成可编译、可执行、可测试的工程实现。
2. 低频段、中频段、毫米波段以及雨散射模块均已通过自动化测试，`ctest` 结果为 `100%` 通过。
3. 实测代表性算例输出与当前实现的物理趋势一致，能够体现：
   - 高频大气吸收增强
   - 雨散射对协调距离的影响
   - 海陆路径差异
   - `d_lm` / `d_tm` 对中频段传播判据的影响
4. 异常输入和边界输入下，当前实现具备基本工程保护能力，未发现未终止迭代或明显数值发散。
5. 当前版本适合作为工程原型、科研算法实现基线和后续外部数据源接入平台。

后续建议如下：

- 增加标准算例库，形成更完整的验收级回归数据集。
- 将 GIS 真实 DEM/海陆数据库接入纳入系统测试。
- 在测试报告中继续补充更多实测场景，特别是海陆混合路径和高雨率工况。
