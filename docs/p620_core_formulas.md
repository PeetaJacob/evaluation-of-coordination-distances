# ITU-R P.620 核心公式整理

## 1. 说明

本文档整理当前工程中**已经实现并直接使用**的 ITU-R P.620 核心公式，按传播模式与频段分类给出。

约束说明：

- 仅整理当前代码中已经实现的公式。
- 不对标准中当前工程**未实现**或**未直接使用**的公式进行推测补写。
- 所有对数均为十进对数，记为 `\log_{10}`。
- 所有变量名保持与当前工程和 P.620 参数一致。

本文覆盖：

- mode (1)
- mode (2)
- gaseous absorption
- rain attenuation 相关公式
- iterative conditions
- contour equations

## 2. 统一符号与单位

| 变量 | 含义 | 单位 |
| --- | --- | --- |
| \( f \) | 频率 | GHz |
| \( p_1 \) | mode (1) 时间百分比 | % |
| \( p \) | `60 GHz ~ 105 GHz` mode (1) 时间百分比 | % |
| \( p_2 \) | mode (2) 时间百分比 | % |
| \( d_i \) | 第 \( i \) 次迭代距离 | km |
| \( d_{\min} \) | 最小起始距离 | km |
| \( d_{\max 1} \) | mode (1) 最大搜索距离 | km |
| \( d_{\max 2} \) | mode (2) 最大搜索距离 | km |
| \( d_1 \) | mode (1) 协调距离 | km |
| \( d_q \) | `60 GHz ~ 105 GHz` 辅助轮廓距离 | km |
| \( d_r \) | mode (2) 主轮廓协调距离 | km |
| \( d_c \) | 海岸距离或雨区等效参数，依上下文定义 | km |
| \( d_{lm} \) | 最长 inland 距离 | km |
| \( d_{tm} \) | 最长 land 距离 | km |
| \( \rho_0 \) | 海平面水汽密度 | g/m\(^3\) |
| \( \rho_{d_{\min}} \) | \( d_{\min} \) 处水汽密度 | g/m\(^3\) |
| \( \rho_i \) | 当前迭代点水汽密度 | g/m\(^3\) |
| \( \gamma_o \) | 氧气吸收比衰减 | dB/km |
| \( \gamma_w \) | 水汽吸收比衰减 | dB/km |
| \( \gamma_{wt} \) | troposcatter 参考水汽比衰减 | dB/km |
| \( \gamma_d \) | ducting 相关附加衰减斜率 | dB/km |
| \( \gamma_{om} \) | `60 GHz ~ 105 GHz` 干空气吸收 | dB/km |
| \( \gamma_{wm} \) | `60 GHz ~ 105 GHz` 水汽吸收 | dB/km |
| \( \gamma_{gm} \) | `60 GHz ~ 105 GHz` 总气体吸收 | dB/km |
| \( \gamma_R \) | 雨衰减比衰减 | dB/km |
| \( L_b(p_1) \) | mode (1) required loss | dB |
| \( L_b(p) \) | `60 GHz ~ 105 GHz` required loss | dB |
| \( L_{bq}(p) \) | `60 GHz ~ 105 GHz` 辅助轮廓 required loss | dB |
| \( L_b(p_2) \) | mode (2) required loss | dB |
| \( A_h \) | 地平线遮蔽附加损耗输入项 | dB |
| \( \theta_h \) | horizon angle | degree |
| \( \zeta_r \) | 路径相关角参数 | degree |
| \( N_0 \) | 海平面折射度 | 无量纲工程量 |
| \( \beta_p \) | 概率参数 | 无量纲 |
| \( R_{p_2} \) | 时间百分比 \( p_2 \) 下雨率 | mm/h |
| \( h_R \) | 雨高 | km |
| \( \rho \) | mode (2) 水汽密度 | g/m\(^3\) |
| \( \epsilon \) | elevation angle | degree |
| \( \epsilon_s \) | 冰散射相关 elevation angle | degree |
| \( G_T \) | 发射天线增益 | dB |
| \( G_\nu \) | 离轴角 \( \nu \) 处天线增益 | dB |
| \( r_E \) | 等效地球半径 | km |

## 3. propagation mode (1)

## 3.1 `100 MHz ~ 790 MHz`，Attachment 2 Section 2

### 公式 (14)

\[
L_1 = L_b(p_1) - A_h
\]

变量定义：

- \( L_1 \)：低频段判据损耗，单位 `dB`
- \( L_b(p_1) \)：required loss，单位 `dB`
- \( A_h \)：地平线遮蔽附加损耗输入项，单位 `dB`

### 公式 (15)

\[
d_i = d_{\min} + i \cdot s
\]

变量定义：

- \( d_i \)：第 \( i \) 次迭代距离，单位 `km`
- \( d_{\min} \)：起始距离，单位 `km`
- \( s \)：步长，单位 `km`

### 公式 (16)

\[
L_{bl} = 142.8 + 20 \log_{10}(f) + 10 \log_{10}(p_1) + 0.1 d_i
\]

变量定义：

- \( L_{bl} \)：陆地路径损耗，单位 `dB`
- \( f \)：频率，单位 `GHz`
- \( p_1 \)：时间百分比，单位 `%`
- \( d_i \)：距离，单位 `km`

### 公式 (17a)

\[
\begin{aligned}
L_{bs,\text{cold}} =\;& 49.91 \log_{10}\!\left(d_i + 1840 f^{1.76}\right) \\
&+ 1.195 f^{0.393} \left(\log_{10}(p_1)\right)^{1.38} d_i^{0.597} \\
&+ (0.01 d_i - 70)(f - 0.1581) \\
&+ \left(0.02 - 2.0 \times 10^{-5} p_1^2\right)d_i \\
&+ 9.72 \times 10^{-9} d_i^2 p_1^2 + 20.2
\end{aligned}
\]

变量定义：

- \( L_{bs,\text{cold}} \)：cold sea 路径损耗，单位 `dB`
- \( f \)：频率，单位 `GHz`
- \( p_1 \)：时间百分比，单位 `%`
- \( d_i \)：距离，单位 `km`

### 公式 (17b)

\[
\begin{aligned}
L_{bs,\text{warm}} =\;& 49.343 \log_{10}\!\left(d_i + 1840 f^{1.58}\right) \\
&+ 1.266 \left(\log_{10}(p_1)\right)^{0.468 + 2.598f} d_i^{0.453} \\
&+ (0.037 d_i - 70)(f - 0.1581) \\
&+ 1.95 \times 10^{-10} d_i^2 p_1^3 + 20.2
\end{aligned}
\]

变量定义：

- \( L_{bs,\text{warm}} \)：warm sea 路径损耗，单位 `dB`
- \( f \)：频率，单位 `GHz`
- \( p_1 \)：时间百分比，单位 `%`
- \( d_i \)：距离，单位 `km`

### 公式 (18)

\[
L_2 = L_{bs} + \left[1 - \exp\left(-5.5 \left(\frac{d_{tm}}{d_i}\right)^{1.1}\right)\right](L_{bl} - L_{bs})
\]

变量定义：

- \( L_2 \)：混合 land/sea 路径损耗，单位 `dB`
- \( L_{bs} \)：对应 sea 类型的路径损耗，单位 `dB`
- \( L_{bl} \)：陆地路径损耗，单位 `dB`
- \( d_{tm} \)：最长 land 距离，单位 `km`
- \( d_i \)：当前距离，单位 `km`

### 低频段迭代终止条件

\[
L_2 \geq L_1
\]

或

\[
d_i \geq d_{\max 1}
\]

---

## 3.2 `790 MHz ~ 60 GHz`，Attachment 2 Section 3

### 公式 (20a)

\[
\gamma_o =
\left(
7.19 \times 10^{-3}
+
\frac{6.09}{f^2 + 0.227}
+
\frac{4.81}{(f - 57)^2 + 1.50}
\right)
f^2 \times 10^{-3}
\]

变量定义：

- \( \gamma_o \)：氧气吸收比衰减，单位 `dB/km`
- \( f \)：频率，单位 `GHz`

### 公式 (20b)

\[
\gamma_o = 10.0
\]

变量定义：

- \( \gamma_o \)：氧气吸收比衰减，单位 `dB/km`

### 公式 (21)

\[
\gamma_w =
\left(
0.050 + 0.0021 \rho + \frac{3.6}{(f - 22.2)^2 + 8.5}
\right)
f^2 \rho \times 10^{-4}
\]

变量定义：

- \( \gamma_w \)：水汽吸收比衰减，单位 `dB/km`
- \( f \)：频率，单位 `GHz`
- \( \rho \)：水汽密度，单位 `g/m^3`

### 公式 (22a)

\[
\gamma_{wt} = \gamma_w(f, 3.0)
\]

变量定义：

- \( \gamma_{wt} \)：troposcatter 参考水汽比衰减，单位 `dB/km`

### 公式 (22b)

\[
A_w = d_{\min} \cdot \gamma_w\!\left(f, \frac{\rho_0 + \rho_{d_{\min}}}{2}\right)
\]

变量定义：

- \( A_w \)：水汽吸收附加损耗，单位 `dB`
- \( d_{\min} \)：起始距离，单位 `km`
- \( \rho_0 \)：海平面水汽密度，单位 `g/m^3`
- \( \rho_{d_{\min}} \)：\( d_{\min} \) 处水汽密度，单位 `g/m^3`

### 公式 (23)

\[
\gamma_d = 0.05\, f^{1/3}
\]

变量定义：

- \( \gamma_d \)：ducting 相关比衰减项，单位 `dB/km`
- \( f \)：频率，单位 `GHz`

### 公式 (24)

\[
A_c = \frac{-6.0}{1 + d_c}
\]

变量定义：

- \( A_c \)：direct coupling 附加项，单位 `dB`
- \( d_c \)：海岸距离，单位 `km`

### 公式 (25)

\[
A_1 = 122.43 + 16.5 \log_{10}(f) + A_h + A_c + A_w
\]

变量定义：

- \( A_1 \)：预计算损耗项，单位 `dB`
- \( A_h \)：地平线遮蔽附加损耗输入项，单位 `dB`

### 公式 (26)

\[
L_3 = L_b(p_1) - A_1
\]

变量定义：

- \( L_3 \)：ducting 判据门限，单位 `dB`

### 公式 (27)

\[
\epsilon_L = 8.5
\]

变量定义：

- \( \epsilon_L \)：经验常数，无量纲

### 公式 (28)

\[
L_f = 25 \log_{10}(f) - 2.5 \left(\log_{10}\left(\frac{f}{2}\right)\right)^2
\]

变量定义：

- \( L_f \)：频率相关损耗项，单位 `dB`

### 公式 (29)

\[
A_2 =
187.36
+
10 \theta_h
+
L_f
-
0.15 N_0
-
10.1 \left(-\log_{10}\left(\frac{p_1}{50}\right)\right)^{0.7}
\]

变量定义：

- \( A_2 \)：troposcatter 预计算损耗项，单位 `dB`
- \( \theta_h \)：horizon angle，单位 `degree`
- \( N_0 \)：海平面折射度，无量纲工程量

### 公式 (30)

\[
L_4 = L_b(p_1) - A_2
\]

变量定义：

- \( L_4 \)：troposcatter 判据门限，单位 `dB`

### 公式 (31)

\[
d_i = d_{\min} + i
\]

变量定义：

- 当前工程固定使用 `1 km` 迭代步长
- \( d_i \)：第 \( i \) 次迭代距离，单位 `km`

### 公式 (32)

\[
A_g = (\gamma_o + \gamma_d)d_i + \sum_{n=1}^{i} \gamma_w(\rho_n) \cdot s
\]

当前工程中：

\[
s = 1 \text{ km}
\]

变量定义：

- \( A_g \)：累计气体吸收损耗，单位 `dB`
- \( \rho_n \)：第 \( n \) 步的水汽密度，单位 `g/m^3`

### 公式 (33)

\[
\tau = 1 - \exp\left(-4.12 \times 10^{-4} d_{lm}^{2.4}\right)
\]

变量定义：

- \( \tau \)：经验中间量，无量纲
- \( d_{lm} \)：最长 inland 距离，单位 `km`

### 公式 (34)

\[
\mu_1 =
\min\left\{
\left[
10^{-d_{tm}/(16 - 6.6\tau)}
+
10^{(0.496 + 0.354\tau)\cdot 5}
\right]^{0.2},
1
\right\}
\]

变量定义：

- \( \mu_1 \)：经验中间量，无量纲
- \( d_{tm} \)：最长 land 距离，单位 `km`

### 公式 (35)

\[
\sigma = \max\left\{-0.6 - \epsilon_L \times 10^{-9} d_i^{3.1}\tau,\,-3.4\right\}
\]

变量定义：

- \( \sigma \)：经验指数项，无量纲

### 公式 (36)

\[
\mu_2 = \min\left\{(2.48 \times 10^{-4} d_i^2)^{\sigma},\,1\right\}
\]

变量定义：

- \( \mu_2 \)：经验中间量，无量纲

### 公式 (37a)

当 \( \zeta_r \leq 70^\circ \) 时：

\[
\mu_4 = 10^{(-0.935 + 0.0176\zeta_r)\log_{10}(\mu_1)}
\]

### 公式 (37b)

当 \( \zeta_r > 70^\circ \) 时：

\[
\mu_4 = 10^{0.3\log_{10}(\mu_1)}
\]

变量定义：

- \( \mu_4 \)：纬度相关修正项，无量纲
- \( \zeta_r \)：路径相关角参数，单位 `degree`

### 公式 (38)

\[
\beta = \beta_p \mu_1 \mu_2 \mu_4
\]

变量定义：

- \( \beta \)：修正概率参数，无量纲

### 公式 (39)

\[
\Gamma =
\frac{1.076}{(2.0058 - \log_{10}\beta)^{1.012}}
\exp\left(
-
\left[
9.51 - 4.8\log_{10}\beta + 0.198(\log_{10}\beta)^2
\right]
10^{-6} d_i^{1.13}
\right)
\]

变量定义：

- \( \Gamma \)：指数控制参数，无量纲

### 公式 (40)

\[
L_5 =
A_g

-
\left(1.2 + 3.7 \times 10^{-3} d_i\right)\log_{10}\left(\frac{p_1}{\beta}\right)

+ 12\left(\frac{p_1}{\beta}\right)^{-\Gamma}
\]

按照当前代码的等价写法：

\[
L_5 =
A_g

+ \left(1.2 + 3.7 \times 10^{-3} d_i\right)\log_{10}\left(\frac{p_1}{\beta}\right)

+ 12\left(\frac{p_1}{\beta}\right)^{-\Gamma}
\]

变量定义：

- \( L_5 \)：ducting 判据损耗，单位 `dB`

### 公式 (41)

\[
L_6 =
20\log_{10}(d_i)
+
5.73 \times 10^{-4}\left(112 - 15\cos(2\zeta_r)\right)d_i
+
(\gamma_o + \gamma_{wt})d_i
\]

变量定义：

- \( L_6 \)：troposcatter 判据损耗，单位 `dB`

### 中频段迭代终止条件

\[
L_5 \geq L_3
\quad \text{且} \quad
L_6 \geq L_4
\]

若未满足，则继续迭代，直到：

\[
d_i \geq d_{\max 1}
\]

---

## 3.3 `60 GHz ~ 105 GHz`，Attachment 2 Section 4

### 公式 (43a)

\[
\gamma_{om} =
\left[
2.0 \times 10^{-4}\left(1 - 1.2 \times 10^{-5} f^{1.5}\right)
+
\frac{4.0}{(f - 63.0)^2 + 0.936}
+
\frac{0.28}{(f - 118.75)^2 + 1.771}
\right]
f^2 \cdot 6.24 \times 10^{-4}
\]

变量定义：

- \( \gamma_{om} \)：干空气吸收，单位 `dB/km`

### 公式 (43b)

\[
\gamma_{om} = 10.0
\]

变量定义：

- \( \gamma_{om} \)：干空气吸收，单位 `dB/km`

### 公式 (44)

\[
\gamma_{wm} =
\left(0.039 + 7.7 \times 10^{-4} f^{0.5}\right) f^2 \cdot 2.369 \times 10^{-4}
\]

变量定义：

- \( \gamma_{wm} \)：水汽吸收，单位 `dB/km`

### 公式 (45)

\[
\gamma_{gm} = \gamma_{om} + \gamma_{wm}
\]

变量定义：

- \( \gamma_{gm} \)：总气体吸收，单位 `dB/km`

### 公式 (46)

\[
L_7 = 92.5 + 20\log_{10}(f) + A_h
\]

变量定义：

- \( L_7 \)：频率与地平线修正项，单位 `dB`

### 公式 (47a)

\[
L_8 = L_b(p) - L_7
\]

变量定义：

- \( L_8 \)：主轮廓门限，单位 `dB`

### 公式 (47b)

\[
L_{8q} = L_{bq}(p) - L_7
\]

变量定义：

- \( L_{8q} \)：辅助轮廓门限，单位 `dB`

### 公式 (48)

\[
d_i = d_{\min} + i \cdot s
\]

当前工程中：

\[
s = 1 \text{ km}
\]

### 公式 (49)

\[
L_9 =
\gamma_{gm} d_i
+
20 \log_{10}(d_i)
+
2.6\left(1 - e^{-d_i/10}\right)\log_{10}\left(\frac{p}{50}\right)
\]

变量定义：

- \( L_9 \)：高频段路径损耗，单位 `dB`

### 高频段迭代终止条件

主轮廓：

\[
L_9 \geq L_8
\quad \text{或} \quad
d_i \geq d_{\max 1}
\]

辅助轮廓：

\[
L_9 \geq L_{8q}
\quad \text{或} \quad
d_i \geq d_1
\]

---

## 4. gaseous absorption 相关公式

当前工程中，气体吸收相关公式包括：

- mode (1), `790 MHz ~ 60 GHz`
  - 公式 `(20)`：\( \gamma_o \)
  - 公式 `(21)`：\( \gamma_w \)
  - 公式 `(22)`：\( \gamma_{wt} \)、\( A_w \)
- mode (1), `60 GHz ~ 105 GHz`
  - 公式 `(43)`：\( \gamma_{om} \)
  - 公式 `(44)`：\( \gamma_{wm} \)
  - 公式 `(45)`：\( \gamma_{gm} \)
- mode (2)
  - 公式 `(55)`：\( \gamma_o \)
  - 公式 `(56)`：\( \gamma_{wv} \)

---

## 5. propagation mode (2)，Attachment 3

## 5.1 当前工程已实现并直接使用的公式

### 公式 (52)

\[
d_c = 3.3 R_{p_2}^{-0.08}
\]

变量定义：

- \( d_c \)：等效雨区尺度参数，单位 `km`
- \( R_{p_2} \)：时间百分比 \( p_2 \) 下雨率，单位 `mm/h`

### 公式 (53)

\[
\eta = (R_{p_2} + 1)^{0.19}
\]

变量定义：

- \( \eta \)：经验参数，无量纲

### 公式 (54)

\[
r_m = 600 R_{p_2}^{-0.5} 10^{-\eta}
\]

变量定义：

- \( r_m \)：缩放距离，单位 `km`

### 公式 (55)

\[
\gamma_o =
\left(
7.19 \times 10^{-3}
+
\frac{6.09}{f^2 + 0.227}
+
\frac{4.81}{(f - 57)^2 + 1.5}
\right)
f^2 \times 10^{-3}
\]

变量定义：

- \( \gamma_o \)：干空气吸收，单位 `dB/km`

### 公式 (56)

\[
\gamma_{wv} =
\left(
0.050 + 0.0021\rho + \frac{3.6}{(f - 22.2)^2 + 8.5}
\right)
f^2 \rho \times 10^{-4}
\]

变量定义：

- \( \gamma_{wv} \)：水汽吸收，单位 `dB/km`
- \( \rho \)：水汽密度，单位 `g/m^3`

### 公式 (60)

\[
\delta = \frac{r_i}{r_E}
\]

\[
h_m = r_E\left(\frac{1}{\cos\delta} - 1\right)
\]

变量定义：

- \( \delta \)：中心角，单位 `radian`
- \( h_m \)：中间高度参数，单位 `km`
- \( r_i \)：当前反向迭代距离，单位 `km`

### 公式 (62)

\[
r_t = h_m \sqrt{1 + \frac{2r_E}{h_m}}
\]

变量定义：

- \( r_t \)：传播几何距离，单位 `km`

### 公式 (63)

\[
r_r =
\sqrt{
(r_E \sin\epsilon)^2 + h_m^2 + 2 h_m r_E

}
- r_E \sin\epsilon
\]

变量定义：

- \( r_r \)：几何距离参数，单位 `km`
- \( \epsilon \)：elevation angle，单位 `degree`

### 公式 (64)

\[
d_e =
r_E \arcsin\left(
\frac{r_r}{h_m + r_E}\cos\epsilon
\right)
\]

变量定义：

- \( d_e \)：主轮廓相关距离，单位 `km`

### 公式 (65)

当 \( h_R \le h_m \) 时：

\[
h_c = h_m
\]

当 \( h_m < h_R < h_m + d_c\tan\epsilon \) 时：

\[
h_c = h_R
\]

否则：

\[
h_c = h_m + d_c\tan\epsilon
\]

变量定义：

- \( h_c \)：有效散射高度，单位 `km`

### 公式 (66)

\[
\Gamma_2 =
\gamma_R r_m
\left(1 - e^{-r_t/r_m}\right)
\]

变量定义：

- \( \Gamma_2 \)：雨衰减项，单位 `dB`

### 公式 (67)

当 \( h_m \le h_R \) 时：

\[
\Gamma_1 =
\gamma_R r_m
\left(1 - e^{-d_e/r_m}\right)
\]

当 \( h_m > h_R \) 时：

\[
\Gamma_1 =
\gamma_R r_m
\left[
\exp\left(
-\frac{(h_m - h_R)\cot\epsilon}{r_m}
\right)
-
\exp\left(-\frac{d_e}{r_m}\right)
\right]
\]

变量定义：

- \( \Gamma_1 \)：雨衰减项，单位 `dB`

### 公式 (68)

\[
\Gamma_b =
\exp\left[
-0.23\left(
\frac{\Gamma_1}{\cos\epsilon} + \Gamma_2
\right)
\right]
\]

变量定义：

- \( \Gamma_b \)：衰减透过因子，无量纲

### 公式 (69)

\[
\Gamma_a =
\exp\left[
-0.23\left(
\frac{\Gamma_1}{\cos\epsilon}
+
\gamma_R \frac{h_c - h_m}{\sin\epsilon}
\right)
\right]
\]

变量定义：

- \( \Gamma_a \)：衰减透过因子，无量纲

### 公式 (70)

\[
C_b =
\frac{4.34}{\gamma_R(1 + \cos\epsilon)}
\left[
1 -
\exp\left(
-0.23\gamma_R
\frac{(h_c - h_m)\sin\epsilon}{1 - \cos\epsilon}
\right)
\right]
\]

变量定义：

- \( C_b \)：散射传输项，无量纲

### 公式 (71)

\[
C_a =
\frac{0.67}{\sin\epsilon_s}
\left[
\exp\left(-1.5(h_c - h_R)\right)
-
\exp\left(
-1.5(h_m - h_R + d_c\tan\epsilon)
\right)
\right]
\]

变量定义：

- \( C_a \)：冰散射传输项，无量纲

### 公式 (72)

\[
C = \Gamma_b C_b + \Gamma_a C_a
\]

变量定义：

- \( C \)：总散射传输项，无量纲

### 公式 (73)

当 \( f < 10 \) 或 \( C_b = 0 \) 时：

\[
10\log_{10}S = 0
\]

\[
S = 1
\]

否则：

\[
10\log_{10}S =
0.005 (f - 10)^{1.7} R_{p_2}^{0.4}
\]

\[
S = 10^{(10\log_{10}S)/10}
\]

变量定义：

- \( S \)：Rayleigh deviation 修正项，无量纲

### 公式 (74a)

当 \( r_t < 270 \) 时：

\[
d_{to} = 0.9 r_t
\]

否则：

\[
d_{to} = 243 + 0.4(r_t - 270)
\]

### 公式 (74b)

当 \( r_t < 220 \) 时：

\[
d_{tv} = 0.85 r_t
\]

否则：

\[
d_{tv} = 187 + 0.4(r_t - 220)
\]

变量定义：

- \( d_{to} \)：干空气等效路径，单位 `km`
- \( d_{tv} \)：水汽等效路径，单位 `km`

### 公式 (75a)

\[
d_{ro} = 0.8 r_r
\]

### 公式 (75b)

\[
d_{rv} = 0.5 r_r
\]

变量定义：

- \( d_{ro} \)：雨区到地面干空气路径，单位 `km`
- \( d_{rv} \)：雨区到地面水汽路径，单位 `km`

### 公式 (76)

\[
A_g = \gamma_o(d_{to} + d_{ro}) + \gamma_{wv}(d_{tv} + d_{rv})
\]

变量定义：

- \( A_g \)：气体吸收总损耗，单位 `dB`

### 公式 (77)

\[
L_r =
173
+
20\log_{10}(r_i)
-
20\log_{10}(f)
-
14\log_{10}(R_{p_2})
-
10\log_{10}(C)
+
10\log_{10}(S)
-
G_T
+
A_g
\]

变量定义：

- \( L_r \)：rain scatter 路径损耗，单位 `dB`

## 5.2 mode (2) 迭代终止条件

当前工程主轮廓采用反向迭代：

\[
r_i = d_{\max 2} - i \cdot s
\]

当前工程中：

\[
s = 1 \text{ km}
\]

终止条件：

\[
L_r < L_b(p_2)
\]

若未满足，则继续迭代，直到：

\[
r_i < d_{\min}
\]

此时结果退化为 \( d_{\min} \)。

---

## 6. rain attenuation 相关公式

当前工程中，雨衰减直接相关公式主要为：

- 公式 `(66)`：\( \Gamma_2 \)
- 公式 `(67)`：\( \Gamma_1 \)
- 公式 `(68)`：\( \Gamma_b \)
- 公式 `(69)`：\( \Gamma_a \)
- 公式 `(70)`：\( C_b \)
- 公式 `(71)`：\( C_a \)
- 公式 `(72)`：\( C \)
- 公式 `(73)`：\( S \)
- 公式 `(76)`：\( A_g \)
- 公式 `(77)`：\( L_r \)

这些公式共同描述了 rain scatter 条件下雨衰减、气体吸收和散射传输的综合影响。

---

## 7. contour equations

## 7.1 协调区综合轮廓规则

当前工程的系统级协调区采用：

\[
d_{\text{coordination}} = \max(d_{\text{mode 1}}, d_{\text{mode 2}})
\]

变量定义：

- \( d_{\text{coordination}} \)：最终协调距离，单位 `km`
- \( d_{\text{mode 1}} \)：mode (1) 协调距离，单位 `km`
- \( d_{\text{mode 2}} \)：mode (2) 协调距离，单位 `km`

## 7.2 mode (2) 辅助轮廓几何公式

### 公式 (78)

\[
\psi_1 = \arctan2\left(
b\sin\omega,\,
2r_b - b\cos\omega
\right)
\]

### 公式 (79)

\[
\psi_2 = \arctan2\left(
b\sin\omega,\,
2r_b + b\cos\omega
\right)
\]

### 公式 (80)

\[
\psi = \psi_1 + \psi_2
\]

### 公式 (81)

\[
d =
\frac{1}{2}
b
\frac{\sin\omega}{\sin\psi_2}
\]

按照当前代码的等价写法：

\[
d =
\frac{0.5\, b \sin\omega}{\sin\psi_2}
\]

### 公式 (82)

\[
\theta_d = \omega - \psi_2
\]

变量定义：

- \( b \)：辅助轮廓基线，单位 `km`
- \( \omega \)：辅助轮廓采样角，单位 `degree`
- \( r_b \)：辅助轮廓反向迭代距离，单位 `km`
- \( \psi_1 \)、\( \psi_2 \)、\( \psi \)：几何角，单位 `degree`
- \( d \)：辅助轮廓点距离，单位 `km`
- \( \theta_d \)：辅助轮廓方向角，单位 `degree`

---

## 8. 当前工程未直接整理的标准公式

以下编号在当前工程中**未直接实现或未直接使用**，因此本文档不补写其解析式：

- mode (1) 相关：`(19)`、`(42)`
- mode (2) 相关：`(50)`、`(51)`、`(57)`、`(58)`、`(59)`、`(61)`

处理原则：

- 对于当前代码未实现的公式，不依据记忆或猜测补写。
- 如后续工程实现相关条目，应在代码与文档中同步补充。
