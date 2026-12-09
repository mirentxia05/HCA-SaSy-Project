# 🚗 Host–Client Architecture (HCA) for Distributed Driving Simulation (UE 4.26 & CARLA)

> **Safety Systems Seminar (SRS) – Winter Semester 2026/2027**
>
> **Chair of Dynamics and Control** · Supervised by *Mateusz Szkatula, M.Sc.*

## 📌 Quick Links & Project Resources

* 📄 **Interim Report (Shared Google Doc):** https://docs.google.com/document/d/13foErdsuFxvRWD0NbKuqCYCpeCoAn_DQPL2EdAJhDCk/edit?usp=sharing

* 📂 Gantt Chart:** https://docs.google.com/spreadsheets/d/1C6Twnu86zSsFBpLJi6yGgSFbaqsr7-BD/edit?usp=sharing&ouid=101829081173338500674&rtpof=true&sd=true
  
* 🎯 **Target Engines:** Unreal Engine `4.26` (Prototype) & CARLA `0.9.15` (Architectural Transfer Concept)

## 🧠 Project Overview

In distributed driving simulations, streaming high-resolution video frames from a simulation server to remote displays consumes heavy network bandwidth and introduces critical end-to-end latency.

This project implements and evaluates a **Host–Client Architecture (HCA)** in **Unreal Engine 4.26** that decouples physics computation from 3D graphical rendering across two networked machines:

* **Host PC (Ubuntu 22.04 LTS):** Runs a headless **Dedicated Server** (`-nullrhi`) acting as the single source of truth (`ROLE_Authority`). It computes vehicle physics, spawns multi-vehicle traffic, and emulates network impairments using Linux `tc netem` (latency, jitter, packet loss, bandwidth limits).

* **Client PC (Windows 11):** Runs a graphical **UE 4.26 Client** (`Development Client`) connected over LAN (**UDP Port `7777`**). It receives compact state updates (`FRepMovement` + custom replicated properties), renders the 3D scene locally on its GPU, and logs telemetry metrics with high-precision timestamps.

## 👥 Team & Work Tracks

| Track | Team Member | Core Responsibilities | 
| ----- | ----- | ----- | 
| **Track A** | **Fran** | Network fundamentals, Ubuntu 22.04 Dedicated Server cross-compilation & setup, Linux `tc netem` impairment profiles. | 
| **Track B** | **Miren**  | State of the art (CARLA vs. UE4), Windows 11 C++ Client design, multi-vehicle actor spawning/replication, UTC timestamp instrumentation. | 
| **Track C** | **Mcjoel** | Measurement fundamentals, experimental test matrix design, automated telemetry parsing, and statistical analysis. | 

## 📅 Project Schedule (Gantt Summary)

*(Tip: Export your updated Excel Gantt chart as `gantt_chart.png`, place it inside a `docs/` folder in this repo, and uncomment the image line below!)*

| Phase | Key Tasks | Timeline (Calendar Weeks) | Status | 
| ----- | ----- | ----- | ----- | 
| **1. Host & Network Setup** | Network fundamentals, Ubuntu 22.04 UE 4.26 server build, `tc netem` profiles | `KW 48 – KW 51` (Nov 23 – Dec 18) | 🟡 In Progress | 
| **2. Client & Report Part 1** | Source code study (CARLA/UE4), Windows 11 setup, **Interim Report (Chapters 1–6)** | `KW 48 – KW 51` (Due **Dec 18**) | 🟡 In Progress | 
| **3. Prototype Integration** | C++ actor spawning & replication, UTC timestamps, LAN Host–Client connection | `KW 49 – KW 51` (Dec 01 – Dec 18) | 🟡 In Progress | 
| **4. Testing & Evaluation** | Baseline & `tc netem` runs (17 configs × 5 runs), latency/FPS/sync error analysis | `KW 52 – KW 01` (Dec 21 – Jan 08) | ⚪ Planned | 
| **5. CARLA Transfer & Final** | Architectural transfer concept to CARLA `0.9.15`, Final Report & Presentation | `KW 01 – KW 02` (Jan 04 – Jan 15) | ⚪ Planned | 

## 📂 Repository Structure (`ClientCode_Ready`)

This repository contains the C++ replication classes and network configuration snippets ready to be integrated into the lab's **Unreal Engine 4.26 C++ Vehicle Template** (`HCA_Prototype`):

```
├── README.md                        # Project overview, team tracks, and integration guide
├── ReplicatedVehicle.h              # Header for the network-replicated AWheeledVehicle subclass
├── ReplicatedVehicle.cpp            # UTC timestamping (Send/Receive), OnRep callback & CSV logger
├── VehicleSpawner.h                 # Header for multi-vehicle load testing spawner
├── VehicleSpawner.cpp               # Server-side actor spawning & continuous test driving inputs
└── DefaultEngine_NetworkSnippet.ini # UE 4.26 IpNetDriver & Player network rate overrides

```

## 📊 Telemetry CSV Output Specification

On the Windows 11 client, `AReplicatedVehicle::OnRep_ServerSendTime()` automatically records metrics upon every UDP state update arrival and exports them to `Saved/Telemetry_<ActorName>_<Timestamp>.csv`:

| Column Name | Type | Unit | Description | 
| ----- | ----- | ----- | ----- | 
| `PacketID` | `int32` | count | Sequential counter of received replication updates per actor. | 
| `ServerSendTime_s` | `double` | seconds | UTC timestamp captured on the Ubuntu Host right before transmission (`FDateTime::UtcNow()`). | 
| `ClientReceiveTime_s` | `double` | seconds | UTC timestamp captured on the Windows Client inside `OnRep_ServerSendTime()`. | 
| `Latency_ms` | `double` | ms | One-way network update latency: `(ClientReceiveTime_s - ServerSendTime_s) * 1000`. | 
| `PositionError_cm` | `float` | cm | 3D Euclidean distance between local client proxy location and authoritative server location. | 
| `ClientFPS` | `float` | Hz | Instantaneous rendering frame rate on the Windows 11 client. | 

> ⚠️ **Lab Requirement (Clock Synchronization):** Before running latency tests, both Ubuntu 22.04 and Windows 11 machines **must synchronize their system clocks via NTP/Chrony** against the same reference server to prevent clock skew in `Latency_ms`.

## 🛠️ Lab Integration Instructions (UE 4.26)

1. **Create Base Project:** Open **Unreal Engine 4.26** on the Windows 11 lab PC $\rightarrow$ **Games** $\rightarrow$ **Vehicle** $\rightarrow$ select **C++** $\rightarrow$ name it `HCA_Prototype`.

2. **Add C++ Classes:** In the Unreal Editor, go to **File** $\rightarrow$ **New C++ Class...**, create `ReplicatedVehicle` (parent: `WheeledVehicle`) and `VehicleSpawner` (parent: `Actor`).

3. **Copy Source Code:** Replace the generated `.h` and `.cpp` files in `Source/HCA_Prototype/` with the files in this repository and build in Visual Studio (`Ctrl + Shift + B`).

4. **Configure Network Rates:** Append the contents of `DefaultEngine_NetworkSnippet.ini` to the bottom of `Config/DefaultEngine.ini` to unlock LAN bandwidth limits (`MaxClientRate=1000000`) and configure `NetServerMaxTickRate`.
