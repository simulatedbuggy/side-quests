# HumanVault — Production Tech Stack & Rough MVP Plan

## TL;DR

**HumanVault** is a privacy-preserving, client-side identity verification platform. Users prove they're real humans to any website — without surrendering personal data — using Zero-Knowledge Proofs generated from their existing online footprints (bank logins, government portals, etc.) via zkTLS.

Below is the **production-grade tech stack** deduced from the three briefs, followed by a **rough MVP** scoped to test the core idea in ≤ 3 months.

---

## 1. Deduced Production-Grade Tech Stack

### A. Client-Side (Browser Extension + Mobile App)

| Layer | Technology | Rationale (from briefs) |
|---|---|---|
| **Browser Extension** | Chrome/Firefox WebExtension (Manifest V3) | The product is described as a "client-side app/extension" that intercepts TLS sessions and generates proofs locally. MV3 is mandatory for Chrome Web Store. |
| **Extension Core Language** | **TypeScript** | Type-safe, large ecosystem, compiles to JS for extension runtime. |
| **Mobile App** | **React Native** or **Flutter** | Briefs mention mobile webview, NFC passport reading (CoreNFC/Android NFC), device biometrics (FaceID/Passkey). Cross-platform needed for Day 1. |
| **NFC / Hardware Bridge** | iOS CoreNFC SDK, Android NFC API (via native modules) | ICAO 9303 ePassport Passive Authentication explicitly mentioned. |
| **ZK Proving Engine** | **Noir** (Aztec) or **Circom** → compiled to **WASM** / **WebGPU** | Brief explicitly names "Noir or Circom circuits compiled to WASM/WebGPU targets". |
| **WASM Runtime** | Browser-native WebAssembly + **Web Workers** (multi-threading) | Brief: "Offload heavy FFT/MSM computations to Web Workers." |
| **WebGPU Acceleration** | Browser WebGPU API (Chrome 113+) | Brief: "WebGPU Accelerator for Mobile Native Proving (<2s render)." |
| **Recursive Proving** | **Plonky2** / STARK-based | Brief explicitly mentions "Plonky2 / STARK-based recursive proving optimized for WebGPU." |
| **Local Credential Store** | IndexedDB (browser) / Secure Enclave (mobile) | Credentials & identity secret key never leave device. FaceID/Passkey gating mentioned. |

### B. zkTLS & Web Proof Engine (MPC-TLS Layer)

| Component | Technology | Rationale |
|---|---|---|
| **MPC-TLS Protocol** | **TLSNotary** architecture (3-party TLS) | Brief: "3-party TLS (3pTLS) or MPC-TLS protocol (e.g., TLSNotary architecture)." |
| **Notary Implementation** | **Rust** (performance-critical, memory-safe) | TLSNotary reference implementation is Rust. Notary must be lightweight and stateless. |
| **Oblivious Transfer** | **VOLE** (Vector Oblivious Transfer) | Brief: "Implement VOLE optimizations to reduce MPC communication bandwidth." |
| **Session Interceptor** | Extension service worker hooks (MV3 `declarativeNetRequest` / `webRequest`) | Captures response headers and encrypted TLS frames client-side. |

### C. Backend Infrastructure

| Component | Technology | Rationale |
|---|---|---|
| **Notary Relay Nodes** | Stateless **Rust** microservices on **Kubernetes** (EKS/GKE) | Brief: "Geographically distributed, stateless Notary relay nodes." |
| **Parsing Schema Registry** | **Git-based** or **IPFS-pinned** versioned registry | Brief: "Versioned, community-driven Parsing Schema Registry updated via lightweight client signatures." No binary extension updates needed. |
| **API Gateway** | **Kong** or **AWS API Gateway** | Route verification requests, rate-limit, and serve the SDK. |
| **Verifier Endpoint** | **Node.js** (Express/Fastify) or **Rust** (Actix-web) | Stateless proof verification service for B2B customers. |
| **Database** | **PostgreSQL** (nullifier collision tracking per verifier domain) | Only stores nullifiers + domain context — **zero PII by design**. |
| **Caching** | **Redis** | Session nonces, freshness challenges, rate-limiting. |
| **CDN** | **Cloudflare** or **AWS CloudFront** | Serve extension assets, SDK bundles, schema registry. |

### D. Universal Verifier SDK (Module E)

| Distribution | Technology | Rationale |
|---|---|---|
| **NPM Package** | TypeScript/JavaScript | Brief: "NPM package." |
| **Rust Crate** | Rust | Brief: "Rust crate." |
| **WASM Bundle** | Single-file WebAssembly (<500 KB) | Brief: "single-file WebAssembly bundle (<500 KB)." |
| **Smart Contract** | Solidity (EVM) / Cairo (Starknet) | Brief: "gas-efficient smart contracts" for on-chain verification. |
| **Performance** | Proof verification <10ms on low-tier hardware | Brief mentions sub-millisecond on server, gas-efficient on-chain. |

### E. DevOps & Security

| Concern | Technology |
|---|---|
| **CI/CD** | GitHub Actions + Docker |
| **Infrastructure as Code** | Terraform |
| **Monitoring** | Prometheus + Grafana |
| **Logging** | ELK Stack (Elasticsearch, Logstash, Kibana) |
| **Secret Management** | HashiCorp Vault or AWS Secrets Manager |
| **Circuit Auditing** | Formal verification + third-party ZK circuit audit |

---

## 2. Rough MVP — "Prove You're Human in 1 Click"

### Goal
Validate the core hypothesis: **Can users generate a ZK proof of humanity from an existing online account, and can a verifier validate it — all without seeing any PII?**

### MVP Scope (≤ 12 weeks)

> [!IMPORTANT]
> The MVP should **not** attempt mobile, NFC passports, WebGPU acceleration, or enterprise infrastructure. Focus exclusively on the browser extension → single proof source → single verifier demo flow.

#### What's IN

| # | Feature | Details |
|---|---|---|
| 1 | **Chrome Extension (MV3)** | Simple popup UI: "Connect & Prove" button. |
| 2 | **Single Proof Source** | Prove ownership of an **active GitHub account** (public, well-structured API, no bank compliance needed). Alternative: Twitter/X or Reddit. |
| 3 | **Simplified zkTLS / Web Proof** | Use **TLSNotary** (existing open-source libraries) to attest that the user owns a real, aged GitHub account. Run a local or hosted Notary node. |
| 4 | **ZK Circuit (Circom/Noir)** | A minimal circuit that proves: "This person owns a GitHub account created > 6 months ago with > 0 contributions" → outputs a proof + nullifier. |
| 5 | **Nullifier Generation** | `Nullifier = Hash(identity_secret ‖ "demo-verifier")` — prevents same user from generating two proofs for the same demo verifier. |
| 6 | **Demo Verifier Web App** | A simple Next.js page with a "Verify with HumanVault" button. Accepts the proof, verifies it server-side (or client-side via WASM), and shows ✅ / ❌. |
| 7 | **Verifier SDK (JS)** | A minimal npm package (`@humanvault/verify`) that any developer can drop into their app — even if v0.1 is just a single `verifyProof(proof)` function. |

#### What's OUT (for MVP)

- Mobile app / NFC passport reading
- WebGPU acceleration / recursive proofs
- Multiple proof sources (banks, government portals)
- Enterprise dashboard, billing, SLAs
- On-chain verification (smart contracts)
- Community-driven Schema Registry
- Geographically distributed Notary relay network

---

### MVP Architecture

```mermaid
graph LR
    subgraph User Device
        A["Chrome Extension<br/>(TypeScript + MV3)"] -->|TLS session| B["TLSNotary<br/>(Local or Hosted Notary)"]
        B -->|Signed attestation| C["ZK Prover<br/>(Circom/Noir → WASM)"]
        C -->|proof.json + nullifier| A
    end

    subgraph Demo Verifier
        D["Next.js Web App<br/>'Verify with HumanVault'"]
        E["Verify SDK<br/>(@humanvault/verify)"]
        D --> E
    end

    A -->|proof.json + nullifier| D
    E -->|✅ Valid / ❌ Invalid| D
```

---

### MVP Tech Stack (Simplified)

| Component | Tech | Why |
|---|---|---|
| Extension | TypeScript, Chrome MV3 | Fastest path to a working browser extension |
| Notary | **TLSNotary** (Rust, self-hosted single node) | Open-source, battle-tested, exactly what the brief describes |
| ZK Circuits | **Circom** + **snarkjs** | Mature tooling, browser WASM support, large community |
| Proof Generation | **snarkjs** (WASM, runs in extension) | Generates Groth16 proofs in-browser |
| Demo Verifier | **Next.js** (React) | Fast to build, SSR for landing page, API routes for verification |
| Verify SDK | **TypeScript** → npm package | Single `verifyProof()` function wrapping snarkjs verify |
| Backend (minimal) | **Node.js** + **SQLite** | Store nullifiers for duplicate detection. SQLite = zero infra. |

---

### MVP Milestones

| Week | Milestone | Deliverable |
|---|---|---|
| **1–2** | Research & Setup | TLSNotary spike: successfully attest a GitHub API response locally. Circom dev environment set up. |
| **3–4** | ZK Circuit v1 | Circom circuit that takes GitHub attestation as private input, outputs proof of "real account" + nullifier. Trusted setup (dev-only). |
| **5–6** | Chrome Extension Shell | MV3 extension with popup UI. User clicks "Connect GitHub" → triggers TLSNotary flow → receives attestation. |
| **7–8** | End-to-End Proving | Extension generates ZK proof in-browser via snarkjs WASM. Proof + nullifier exported as JSON. |
| **9–10** | Demo Verifier App | Next.js app: "Verify with HumanVault" button. Accepts proof, verifies, checks nullifier uniqueness. |
| **11–12** | Polish & Launch | Minimal npm SDK. Landing page. Record demo video. Deploy Notary node. Publish extension (unlisted). Gather feedback from 50 early users. |

---

## User Review Required

> [!IMPORTANT]
> **Proof Source Selection**: The MVP plan uses **GitHub** as the initial proof source because it's developer-friendly and doesn't require regulatory compliance. However, if you want to target a non-developer audience from Day 1, we should pick a different source (e.g., Google account age, bank login). Which do you prefer?

> [!IMPORTANT]
> **Hosted vs. Local Notary**: For the MVP, should the TLSNotary Notary node be self-hosted on a cloud VM (simpler for users, slightly less "trustless") or run locally on the user's machine (harder UX, more aligned with the "permissionless" thesis)?

> [!WARNING]
> **ZK Proving Time**: Even with Circom/snarkjs, in-browser Groth16 proof generation for a moderately complex circuit can take 15–30 seconds on average hardware. The MVP should display a clear progress indicator. WebGPU acceleration is explicitly deferred to post-MVP.

## Open Questions

1. **Team composition**: Do you have Rust engineers (needed for TLSNotary / Notary node work) or is the team primarily TypeScript/JS?
2. **Target audience for MVP testing**: Developers (→ GitHub makes sense), or general consumers (→ need a simpler proof source)?
3. **Budget for infrastructure**: Self-hosted Notary node on a single VPS (~$20/mo) is fine for MVP, but do you want to explore free-tier cloud options?
4. **Open-source strategy**: The briefs mention an open-source community tier. Should the MVP extension and circuits be open-sourced from Day 1 to build community trust?

## Verification Plan

### Manual Verification
- **End-to-end demo**: A user installs the extension, connects GitHub, generates a proof, and verifies it on the demo app — all without any PII leaving the browser.
- **Nullifier collision test**: Same user tries to verify twice on the same demo verifier → second attempt is rejected.
- **Proof tampering test**: Modify a byte in `proof.json` → verification fails.
- **50-user early access**: Share with developer communities (HN, Reddit r/crypto, r/privacy) and collect qualitative feedback on UX and trust perception.
