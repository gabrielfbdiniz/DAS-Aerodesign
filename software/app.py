"""
DAS V2.1 Ground Suite — Interface Local 100% Offline (AeroDesign ITA)

Executar a partir da raiz do repositorio:
    streamlit run software/app.py

3 abas principais:
  1. Pista & Telemetria (operacao em voo e comandos remotos SEM abrir o aviao!)
  2. Pos-Processamento & Exportacao CSV (graficos por area + .csv p/ Julia/Python)
  3. Bancada & Bring-up (assistente grafico de 1 clique para o Shell Zephyr via USB-C)
"""

from __future__ import annotations

from pathlib import Path
import sys
import numpy as np
import pandas as pd
import plotly.graph_objects as go
from plotly.subplots import make_subplots
import streamlit as st

sys.path.insert(0, str(Path(__file__).resolve().parent))

from das_core.analytics import compute_flight_summary, compute_local_enu, compute_vibration_fft, tables_to_dataframes
from das_core.exporter import export_dataframes_to_zip_bytes
from das_core.protocol import (
    CARR_SOLN_NAMES,
    MsgId,
    SENSOR_BITS,
    decode_log_bytes,
    pack_command,
)
from das_core.simulator import generate_synthetic_flight_bin
from das_core.telemetry_link import (
    HAS_PYSERIAL,
    list_serial_ports,
    send_binary_command,
    send_shell_command,
)

st.set_page_config(
    page_title="DAS V2.1 — AeroDesign ITA",
    page_icon="✈️",
    layout="wide",
)

st.title("✈️ DAS V2.1 — Estação de Solo, Pós-Processamento e Bancada")
st.caption("AeroDesign ITA • Operação 100% Offline (Localhost) • Protocolo Binário v1")

# Cache do voo sintetico para resposta instantanea na pista/demonstracao
@st.cache_data(show_spinner=False)
def load_demo_flight() -> tuple[bytes, dict[str, pd.DataFrame], dict[str, int]]:
    raw = generate_synthetic_flight_bin(duration_s=70.0, imu_hz=200, seed=42)
    tables, stats = decode_log_bytes(raw)
    return raw, tables_to_dataframes(tables), stats


tab_pista, tab_post, tab_bench = st.tabs(
    [
        "📡 Pista & Telemetria (Sem Abrir o Avião)",
        "📊 Pós-Processamento & Exportação CSV",
        "🔧 Bancada & Bring-up (USB-C Shell)",
    ]
)

# =============================================================================
# ABA 1 — PISTA & TELEMETRIA (OPERACAO EM TEMPO REAL + COMANDOS REMOTOS)
# =============================================================================
with tab_pista:
    st.subheader("Operação em Pista — Diagnóstico ao Vivo e Comandos Remotos")
    st.info(
        "Projetada para manter o **DAS V2.1 100% do tempo dentro do compartimento de carga**: "
        "acompanhe a saúde dos sensores, converse sobre desempenho com o piloto e abra/feche "
        "arquivos de voo no MicroSD pelo enlace de telemetria (`J505`) sem desmontar a aeronave."
    )

    col_conn, col_cmd = st.columns([1.1, 1.4])

    with col_conn:
        mode = st.radio(
            "Fonte de Telemetria:",
            ["Simulação de Voo (Offline — Demonstração)", "Rádio / USB-C Real (Porta COM)"],
            horizontal=True,
        )
        selected_port = None
        baud = 57600
        if mode.startswith("Rádio"):
            ports = list_serial_ports()
            if not HAS_PYSERIAL:
                st.error("`pyserial` não instalado. Rode `pip install -r software/requirements.txt`.")
            elif not ports:
                st.warning("Nenhuma porta COM detectada. Conecte o rádio (XBee/SiK) ou USB-C e clique em Atualizar.")
            else:
                labels = [f"{p['device']} — {p['description']}" for p in ports]
                idx = st.selectbox("Porta Serial:", range(len(labels)), format_func=lambda i: labels[i])
                selected_port = ports[idx]["device"]
            baud = st.selectbox("Baud Rate:", [57600, 115200, 38400], index=0)
            st.button("🔄 Atualizar Portas")

    with col_cmd:
        st.markdown("**Comandos Remotos para o Avião (1 clique — `J505` / `J201`):**")
        c1, c2, c3, c4 = st.columns(4)
        cmd_feedback = None

        def _dispatch_cmd(name: str, cmd_id: MsgId, param: int = 0) -> str | None:
            frame = pack_command(cmd_id, param=param)
            if mode.startswith("Simulação"):
                return f"[SIMULAÇÃO] Comando `{name}` enviado ({len(frame)} B, CRC OK) → ACK OK!"
            if selected_port:
                try:
                    resp = send_binary_command(selected_port, frame, baudrate=baud)
                    return f"Comando `{name}` enviado para `{selected_port}` ({len(resp)} B recebidos)."
                except Exception as exc:
                    st.error(f"Erro ao enviar `{name}`: {exc}")
                    return None
            st.warning("Selecione uma porta COM primeiro.")
            return None

        if c1.button("🎯 Zerar Pista\n(QFE + Pitot + Tare)", use_container_width=True):
            cmd_feedback = _dispatch_cmd("CMD_CAL_ZERO (QFE+Pitot+Tare)", MsgId.CMD_CAL_ZERO, 0x07)
        if c2.button("⏺️ Novo Voo\n(Iniciar Log SD)", use_container_width=True):
            cmd_feedback = _dispatch_cmd("CMD_LOG_START", MsgId.CMD_LOG_START, 0)
        if c3.button("⏹️ Fechar Log\n(Sync MicroSD)", use_container_width=True):
            cmd_feedback = _dispatch_cmd("CMD_LOG_STOP", MsgId.CMD_LOG_STOP, 0)
        if c4.button("🚩 Marcar Evento\n(Decolagem/Manobra)", use_container_width=True):
            cmd_feedback = _dispatch_cmd("CMD_MARK_EVENT (Manobra)", MsgId.CMD_MARK_EVENT, 2)

        if cmd_feedback:
            st.success(cmd_feedback)

    st.divider()

    # Visualizacao ao vivo (no modo simulacao permite deslizar o tempo do voo)
    _, sim_dfs, _ = load_demo_flight()
    if mode.startswith("Simulação"):
        t_now = st.slider(
            "⏱️ Linha do tempo do voo simulado (arraste para ver o painel mudar da decolagem ao pouso):",
            min_value=1.0,
            max_value=70.0,
            value=37.0,
            step=0.5,
        )

        # Pega ultima amostra <= t_now de cada tabela
        def _latest(name: str) -> pd.Series | None:
            df = sim_dfs.get(name)
            if df is None or df.empty:
                return None
            sub = df[df["time_s"] <= t_now]
            return sub.iloc[-1] if not sub.empty else df.iloc[0]

        h = _latest("health")
        b = _latest("baro_mag")
        g = _latest("gnss")
        v = _latest("vesc_can1")
        a = _latest("airdata_can2")
        att = _latest("attitude")
        rc = _latest("rc_sbus")
        surf = _latest("surfaces_can2")

        # Semafaro de saude dos 9 subsistemas
        st.markdown("#### Saúde dos Subsistemas Embarcados (Diagnóstico em Voo)")
        smask = int(h["sensor_mask"]) if h is not None else 0
        cols_s = st.columns(5)
        for bit, sname in SENSOR_BITS.items():
            ok = (smask & (1 << bit)) != 0
            cols_s[bit % 5].markdown(f"{'🟢' if ok else '🔴'} **{sname}**")

        # KPIs instantaneos para o piloto
        st.markdown("#### Painel de Voo (Discussão Imediata com o Piloto)")
        k1, k2, k3, k4, k5, k6 = st.columns(6)
        k1.metric("Altitude QFE", f"{b['alt_qfe_m']:.1f} m" if b is not None else "—")
        k2.metric("Velocidade Ar (TAS)", f"{a['tas_mps']:.1f} m/s" if a is not None else "—",
                  f"{a['tas_mps']*3.6:.0f} km/h" if a is not None else None)
        k3.metric("Fator de Carga", f"{surf['load_factor_g']:.2f} g" if surf is not None else "—")
        k4.metric("VESC (Tensão / Corr.)",
                  f"{v['v_batt_v']:.1f} V" if v is not None else "—",
                  f"{v['i_batt_a']:.1f} A ({v['power_w']:.0f} W)" if v is not None else None)
        k5.metric("GNSS / RTK",
                  CARR_SOLN_NAMES.get(int(g["carr_soln"]), "—") if g is not None else "—",
                  f"{int(g['num_sv'])} sats • hAcc {g['hacc_m']*100:.1f} cm" if g is not None else None)
        k6.metric("MicroSD / Estado",
                  str(h["state_name"]) if h is not None else "—",
                  f"Livre: {int(h['sd_free_mb'])/1024:.1f} GB" if h is not None else None)

        # Janela deslizante dos ultimos 25 s
        t_win = max(0.0, t_now - 25.0)
        g_col1, g_col2 = st.columns([1.6, 1.0])
        with g_col1:
            fig_live = make_subplots(specs=[[{"secondary_y": True}]])
            b_win = sim_dfs["baro_mag"][(sim_dfs["baro_mag"]["time_s"] >= t_win) & (sim_dfs["baro_mag"]["time_s"] <= t_now)]
            a_win = sim_dfs["airdata_can2"][(sim_dfs["airdata_can2"]["time_s"] >= t_win) & (sim_dfs["airdata_can2"]["time_s"] <= t_now)]
            fig_live.add_trace(go.Scatter(x=b_win["time_s"], y=b_win["alt_qfe_m"], name="Altitude QFE [m]", line=dict(width=2.5)), secondary_y=False)
            fig_live.add_trace(go.Scatter(x=a_win["time_s"], y=a_win["tas_mps"], name="TAS [m/s]", line=dict(width=2.5, dash="dot")), secondary_y=True)
            fig_live.update_layout(height=300, margin=dict(l=10, r=10, t=30, b=10), title="Janela Ao Vivo (Últimos 25 s)")
            fig_live.update_yaxes(title_text="Altitude [m]", secondary_y=False)
            fig_live.update_yaxes(title_text="Velocidade [m/s]", secondary_y=True)
            st.plotly_chart(fig_live, use_container_width=True)

        with g_col2:
            if rc is not None:
                ch_names = ["CH1 Ail", "CH2 Prof", "CH3 Motor", "CH4 Leme", "CH5 Log", "CH6 Aux"]
                ch_pct = [(rc[f"ch{i}"] - 172.0) / (1811.0 - 172.0) * 100.0 for i in range(1, 7)]
                fig_rc = go.Figure(go.Bar(x=ch_pct, y=ch_names, orientation="h", marker_color="#2563eb"))
                fig_rc.update_layout(
                    height=300,
                    margin=dict(l=10, r=10, t=30, b=10),
                    title=f"Rádio SBUS (Roll {att['roll_deg']:.1f}° | Pitch {att['pitch_deg']:.1f}°)",
                    xaxis=dict(range=[0, 100], title="%"),
                )
                st.plotly_chart(fig_rc, use_container_width=True)
    else:
        st.info(
            "Conectado ao rádio de telemetria real (`J505`), os pacotes `0x01..0x0A` serão "
            "decodificados pelo mesmo `StreamParser` e salvos automaticamente em backup local "
            "no notebook enquanto o painel exibe os dados em tempo real."
        )


# =============================================================================
# ABA 2 — POS-PROCESSAMENTO DE VOO & EXPORTACAO CSV (JULIA / PYTHON)
# =============================================================================
with tab_post:
    st.subheader("Pós-Processamento de Logs `.bin` e Exportação `.csv` para Julia / Python")

    col_up, col_demo = st.columns([2, 1])
    with col_up:
        uploaded = st.file_uploader("Carregar arquivo `.bin` do MicroSD (`J501`):", type=["bin"])
    with col_demo:
        st.write("")
        st.write("")
        use_demo = st.button("✈️ Carregar Voo Sintético AeroDesign (70 s)", use_container_width=True)

    if uploaded is not None:
        raw_bytes = uploaded.read()
        tables, stats = decode_log_bytes(raw_bytes)
        st.session_state["post_dfs"] = tables_to_dataframes(tables)
        st.session_state["post_stats"] = stats
        st.session_state["post_name"] = Path(uploaded.name).stem
    elif use_demo or "post_dfs" not in st.session_state:
        _, demo_dfs, demo_stats = load_demo_flight()
        st.session_state["post_dfs"] = demo_dfs
        st.session_state["post_stats"] = demo_stats
        st.session_state["post_name"] = "voo_sintetico_aerodesign"

    dfs: dict[str, pd.DataFrame] = st.session_state["post_dfs"]
    stats: dict[str, int] = st.session_state["post_stats"]
    flight_name: str = st.session_state["post_name"]
    summary = compute_flight_summary(dfs)

    st.success(
        f"**Log ativo:** `{flight_name}` • **{stats['frames_ok']:,}** pacotes válidos • "
        f"**{stats['crc_errors']}** erros de CRC • **{stats['bytes_total']/1024:.1f} KB**"
    )

    # KPIs principais do voo
    m1, m2, m3, m4, m5, m6 = st.columns(6)
    m1.metric("Duração", f"{summary.get('duration_s', 0):.1f} s")
    m2.metric("Corrida Decolagem", f"{summary.get('takeoff_dist_m', 0):.1f} m",
              f"{summary.get('takeoff_time_s', 0):.1f} s" if "takeoff_time_s" in summary else None)
    m3.metric("Altitude Máx (QFE)", f"{summary.get('max_alt_qfe_m', 0):.1f} m")
    m4.metric("TAS Máxima", f"{summary.get('max_tas_mps', 0):.1f} m/s")
    m5.metric("Fator de Carga Máx", f"{summary.get('max_load_factor_g', 0):.2f} g")
    m6.metric("Propulsão VESC", f"{summary.get('max_power_w', 0):.0f} W pico",
              f"{summary.get('consumed_mah', 0):.0f} mAh ({summary.get('energy_wh', 0):.2f} Wh)")

    # Download de todos os CSVs padronizados em 1 clique
    zip_bytes = export_dataframes_to_zip_bytes(dfs, prefix=flight_name)
    st.download_button(
        label="⬇️ Baixar Todos os CSVs Padronizados (.zip para Julia / Python / Matplotlib)",
        data=zip_bytes,
        file_name=f"{flight_name}_csv.zip",
        mime="application/zip",
        type="primary",
    )

    # Sub-abas organizadas por area do AeroDesign
    st_perf, st_prop, st_ctrl, st_struct, st_code = st.tabs(
        [
            "🛫 Desempenho & Aerodinâmica",
            "⚡ Propulsão (VESC CAN1)",
            "🎮 Estabilidade & Controle (SBUS × Superfícies)",
            "🏗️ Estruturas & Aeroelasticidade (FFT BMI088)",
            "💻 Como Abrir em Julia / Python",
        ]
    )

    with st_perf:
        c_left, c_right = st.columns(2)
        if "gnss" in dfs:
            g_enu = compute_local_enu(dfs["gnss"])
            fig_traj = go.Figure()
            fig_traj.add_trace(
                go.Scatter(
                    x=g_enu["east_m"],
                    y=g_enu["north_m"],
                    mode="lines+markers",
                    marker=dict(size=4, color=g_enu["up_m"], colorscale="Viridis", showscale=True, colorbar=dict(title="Alt [m]")),
                    name="Trajetória 2D",
                )
            )
            fig_traj.update_layout(
                title="Trajetória Local 100% Offline (East × North em metros)",
                xaxis_title="East [m]",
                yaxis_title="North [m]",
                yaxis_scaleanchor="x",
                height=380,
            )
            c_left.plotly_chart(fig_traj, use_container_width=True)

        if "baro_mag" in dfs and "airdata_can2" in dfs:
            fig_av = make_subplots(specs=[[{"secondary_y": True}]])
            fig_av.add_trace(go.Scatter(x=dfs["baro_mag"]["time_s"], y=dfs["baro_mag"]["alt_qfe_m"], name="Alt QFE Baro [m]"), secondary_y=False)
            fig_av.add_trace(go.Scatter(x=dfs["airdata_can2"]["time_s"], y=dfs["airdata_can2"]["tas_mps"], name="Velocidade Ar TAS [m/s]"), secondary_y=True)
            if "gnss" in dfs:
                fig_av.add_trace(go.Scatter(x=dfs["gnss"]["time_s"], y=dfs["gnss"]["v_ground_mps"], name="Vel. Solo GNSS [m/s]", line=dict(dash="dot")), secondary_y=True)
            fig_av.update_layout(title="Altitude e Velocidade ao Longo do Voo", xaxis_title="Tempo [s]", height=380)
            fig_av.update_yaxes(title_text="Altitude [m]", secondary_y=False)
            fig_av.update_yaxes(title_text="Velocidade [m/s]", secondary_y=True)
            c_right.plotly_chart(fig_av, use_container_width=True)

        if "airdata_can2" in dfs:
            ad = dfs["airdata_can2"]
            fig_pit = go.Figure()
            for k in range(1, 5):
                fig_pit.add_trace(go.Scatter(x=ad["time_s"], y=ad[f"dp{k}_pa"], name=f"Pitot {k} ΔP [Pa]"))
            fig_pit.update_layout(title="Pressão Diferencial — 4 Tubos de Pitot (CAN2)", xaxis_title="Tempo [s]", yaxis_title="ΔP [Pa]", height=300)
            st.plotly_chart(fig_pit, use_container_width=True)

    with st_prop:
        if "vesc_can1" in dfs:
            v = dfs["vesc_can1"]
            fig_p = make_subplots(rows=2, cols=1, shared_xaxes=True, subplot_titles=("Tensão e Corrente da Bateria", "Potência Elétrica e ERPM"))
            fig_p.add_trace(go.Scatter(x=v["time_s"], y=v["i_batt_a"], name="I_batt [A]"), row=1, col=1)
            fig_p.add_trace(go.Scatter(x=v["time_s"], y=v["v_batt_v"], name="V_batt [V]"), row=1, col=1)
            fig_p.add_trace(go.Scatter(x=v["time_s"], y=v["power_w"], name="Potência [W]"), row=2, col=1)
            fig_p.add_trace(go.Scatter(x=v["time_s"], y=v["erpm"] / 100.0, name="ERPM / 100"), row=2, col=1)
            fig_p.update_layout(height=520, xaxis2_title="Tempo [s]")
            st.plotly_chart(fig_p, use_container_width=True)

    with st_ctrl:
        if "attitude" in dfs and "surfaces_can2" in dfs and "rc_sbus" in dfs:
            att = dfs["attitude"]
            surf = dfs["surfaces_can2"]
            rc = dfs["rc_sbus"]
            fig_c = make_subplots(rows=2, cols=1, shared_xaxes=True, subplot_titles=("Atitude (Roll / Pitch)", "Comando Rádio SBUS (CH2 Profundor) × Deflexão Real (CAN2)"))
            fig_c.add_trace(go.Scatter(x=att["time_s"], y=att["roll_deg"], name="Roll [°]"), row=1, col=1)
            fig_c.add_trace(go.Scatter(x=att["time_s"], y=att["pitch_deg"], name="Pitch [°]"), row=1, col=1)
            # Converte CH2 SBUS centrado em 992 para escala comparavel em graus
            cmd_elev_deg = (rc["ch2"] - 992.0) / 38.0
            fig_c.add_trace(go.Scatter(x=rc["time_s"], y=cmd_elev_deg, name="Comando SBUS CH2 [° eq.]", line=dict(dash="dot")), row=2, col=1)
            fig_c.add_trace(go.Scatter(x=surf["time_s"], y=surf["elev_deg"], name="Deflexão Real Profundor [°]"), row=2, col=1)
            fig_c.update_layout(height=520, xaxis2_title="Tempo [s]")
            st.plotly_chart(fig_c, use_container_width=True)

    with st_struct:
        imu_choice = st.selectbox("Sensor IMU para análise espectral:", ["imu_bmi088", "imu_icm42688"])
        if imu_choice in dfs:
            idf = dfs[imu_choice]
            tmax = float(idf["time_s"].max())
            t_range = st.slider("Janela de tempo para FFT [s]:", 0.0, tmax, (15.0, min(50.0, tmax)))
            axis = st.radio("Eixo:", ["az_mps2", "ay_mps2", "ax_mps2"], horizontal=True)

            freqs, amp, fs = compute_vibration_fft(idf, axis=axis, t_start=t_range[0], t_end=t_range[1])
            c_nz, c_fft = st.columns(2)

            fig_nz = go.Figure()
            fig_nz.add_trace(go.Scatter(x=idf["time_s"], y=-idf["az_mps2"] / 9.80665, name="Fator de carga nz [g]"))
            fig_nz.update_layout(title=f"Fator de Carga Vertical ({imu_choice})", xaxis_title="Tempo [s]", yaxis_title="nz [g]", height=360)
            c_nz.plotly_chart(fig_nz, use_container_width=True)

            fig_fft = go.Figure()
            fig_fft.add_trace(go.Scatter(x=freqs, y=amp, name=f"FFT {axis}"))
            fig_fft.update_layout(
                title=f"Espectro de Vibração FFT ({imu_choice}, fs={fs:.0f} Hz) — Aeroelasticidade",
                xaxis_title="Frequência [Hz]",
                yaxis_title="Amplitude [m/s²]",
                height=360,
            )
            c_fft.plotly_chart(fig_fft, use_container_width=True)

    with st_code:
        st.markdown("**Exemplo pronto em Julia (`CSV.jl` + `DataFrames.jl` + `PyPlot`/`Plots`):**")
        st.code(
            """using CSV, DataFrames, Plots

baro = CSV.read("baro_mag.csv", DataFrame)
vesc = CSV.read("vesc_can1.csv", DataFrame)
bmi  = CSV.read("imu_bmi088.csv", DataFrame)

plot(baro.time_s, baro.alt_qfe_m, xlabel="Tempo [s]", ylabel="Altitude QFE [m]", label="MS5611")
""",
            language="julia",
        )
        st.markdown("**Exemplo pronto em Python (`pandas` + `matplotlib`):**")
        st.code(
            """import pandas as pd
import matplotlib.pyplot as plt

baro = pd.read_csv("baro_mag.csv")
plt.plot(baro["time_s"], baro["alt_qfe_m"])
plt.xlabel("Tempo [s]"); plt.ylabel("Altitude QFE [m]"); plt.grid(True); plt.show()
""",
            language="python",
        )


# =============================================================================
# ABA 3 — BANCADA & BRING-UP (ASSISTENTE GRAFICO DO ZEPHYR SHELL VIA USB-C)
# =============================================================================
with tab_bench:
    st.subheader("Assistente de Bancada — Comandos do Zephyr Shell via USB-C (`J201`)")
    st.markdown(
        "Conecta diretamente no console `das> ` da placa soldada (com **DTR ativado automaticamente**) "
        "para executar os testes do [docs/BRINGUP_AND_VALIDATION.md](../docs/BRINGUP_AND_VALIDATION.md) "
        "sem precisar decorar comandos."
    )

    ports_b = list_serial_ports()
    port_b = None
    if not ports_b:
        st.warning("Nenhuma placa DAS V2.1 detectada na USB-C. Conecte o cabo em `J201` e atualize.")
    else:
        labels_b = [f"{p['device']} — {p['description']}" for p in ports_b]
        idx_b = st.selectbox("Porta COM da DAS V2.1 (USB-C):", range(len(labels_b)), format_func=lambda i: labels_b[i], key="bench_port")
        port_b = ports_b[idx_b]["device"]

    if "bench_log" not in st.session_state:
        st.session_state["bench_log"] = ""

    quick_cmds = [
        ("ℹ️ Info / Clock", "das info"),
        ("💡 Teste UI (RGB+Bip)", "das ui test"),
        ("🧭 Status IMUs", "das imu status"),
        ("📈 Ler IMUs", "das imu read"),
        ("🌡️ Baro MS5611", "das baro"),
        ("🧲 Mag IST8310", "das mag"),
        ("🔍 Scan I2C1", "i2c scan i2c@40005400"),
        ("🛰️ GNSS Dump (3s)", "das gnss dump 3"),
        ("💾 Teste MicroSD", "das sd test"),
        ("🔌 Loopback CAN1↔CAN2", "das can loopback"),
        ("🎮 Ler SBUS (3s)", "das rc sbus 3"),
        ("⬆️ Entrar USB DFU", "das dfu"),
    ]

    cols_q = st.columns(4)
    for i, (label, cmd) in enumerate(quick_cmds):
        if cols_q[i % 4].button(label, use_container_width=True, key=f"qcmd_{i}"):
            if not port_b:
                st.error("Selecione a porta COM USB-C da placa primeiro.")
            else:
                try:
                    wait_s = 3.6 if " 3" in cmd else 0.8
                    out = send_shell_command(port_b, cmd, read_s=wait_s)
                    st.session_state["bench_log"] += f"\n$ {cmd}\n{out}\n"
                except Exception as exc:
                    st.error(f"Falha na comunicação serial: {exc}")

    custom_cmd = st.text_input("Ou digite qualquer comando do Shell:", placeholder="ex.: das imu stream 10")
    if st.button("Enviar Comando") and custom_cmd.strip():
        if not port_b:
            st.error("Selecione a porta COM USB-C primeiro.")
        else:
            try:
                out = send_shell_command(port_b, custom_cmd, read_s=1.0)
                st.session_state["bench_log"] += f"\n$ {custom_cmd}\n{out}\n"
            except Exception as exc:
                st.error(f"Falha: {exc}")

    st.text_area("Saída do Console (`das> `):", value=st.session_state["bench_log"], height=260)
