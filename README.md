
# Agentic System Architectures: Linear vs. Orchestrator

**Course:** COMP1029 / COMP1011 (Işık Üniversitesi)  
**Team Members:** Merve Alar & Ayşe Korkut  

## 📌 Project Overview
This repository contains an experimental framework for evaluating and improving multi-agent AI architectures. We implemented and compared two distinct systems designed to automate the Software Development Lifecycle (SDLC). The primary goal was to identify the weaknesses of a baseline system and introduce architectural improvements to enhance reliability, quality assurance, and system coordination.

## 🏗️ Architecture Models
* **Baseline System (Sequential):** A loosely-coupled linear pipeline where specialized agents pass data forward without cross-checking or verification.
* **Improved System (Orchestrator):** A centralized pipeline where a Master Agent acts as the orchestrator. We introduced a deterministic **Reviewer/Verifier** agent to rigorously validate data structures, dependencies, and security rules before granting `FINAL_APPROVAL`.

## ✨ Key Improvements Implemented
1.  **Deterministic Verification:** Replaced blind LLM trust with strict, execution-ready structural and logical checks.
2.  **Structured Feedback Loops:** Failed verifications are dynamically routed back to the responsible agent for correction, rather than failing the entire pipeline.
3.  **Selective Context Sharing:** Agents only receive task-relevant data (e.g., the Security Auditor only sees the firmware and security constraints) to optimize focus and reduce token bloat.

## 📊 Experimental Highlights
Both systems successfully completed the test scenario with 100% functional accuracy. However, the improved system demonstrated significantly higher engineering maturity:
* **Traceability & Auditability:** The improved system produced deterministic `verification_report.json` artifacts, proving its own reliability.
* **Formatting Accuracy:** Highlighted the LLM's tendency to hallucinate formatting (e.g., injecting markdown code fences into `.cpp` source files) and the necessity of structural verification.
* **The Cost of Quality:** The enhanced verification process required a strict trade-off. The baseline system used **4,470 tokens**, while the improved orchestrator system consumed **18,922 tokens** (a ~4.2x increase) to mathematically guarantee correctness.

*(For an in-depth analysis of the performance metrics, cost-benefit trade-offs, and reflections on human-AI collaboration, please refer to our final PDF report).*

## 🚀 Repository Structure & Usage
1. Clone the repository to your local machine.
2. Navigate to the specific system directory (`/baseline_system` or `/improved_system`).
3. Install the required dependencies: `pip install -r requirements.txt`
4. Execute the main orchestrator script: `python main.py`
