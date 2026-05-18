# C 方程求解器（含 x）

输入一个包含 `x` 的等式，支持：
- 加减乘除：`+ - * /`
- 括号：`()`
- 分式：如 `3/4`、`(x+1)/2`

当前版本支持：
- 一元一次方程（如 `2*x+3=11`）
- 一元二次方程（如 `x*x=1`、`(x+1)*(x-1)=0`）

限制：
- 最高支持二次项，三次及以上会报错
- 除法分母不能含 `x`，且不能为 0（例如 `x/(x+1)` 会报错）

## 本地运行

```bash
make
./equation_solver
```

程序会持续等待输入，输入 `exit` / `quit` / `q` 才退出。

示例输入：

```text
(x+1)/2 = 3/4
```

## Docker 一键部署

```bash
docker compose build
docker compose run --rm solver 
```

启动后在容器终端输入等式即可。

如果在 Windows 下看到方向键变成 `^[[D` 这类字符，建议使用支持 ANSI/TTY 的终端（Windows Terminal、PowerShell），并使用：

```bash
docker compose run --rm solver
```
