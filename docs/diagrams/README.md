# Diagrams

JPG images of every Mermaid diagram in the main [README](../../README.md).

| # | Diagram | Image |
|---|---------|-------|
| 1 | Code architecture (module dependencies) | [01-code-architecture.jpg](01-code-architecture.jpg) |
| 2 | Data flow (text input → Part 1 → Part 2 → log) | [02-data-flow.jpg](02-data-flow.jpg) |
| 3 | Program menu | [03-program-menu.jpg](03-program-menu.jpg) |
| 4 | Data model (ER diagram of on-disk structures) | [04-data-model.jpg](04-data-model.jpg) |
| 5 | Sequential file layout (f = 4) | [05-sequential-file-layout.jpg](05-sequential-file-layout.jpg) |
| 6 | Index-sequential file layout | [06-index-sequential-layout.jpg](06-index-sequential-layout.jpg) |
| 7 | Search by key | [07-search-algorithm.jpg](07-search-algorithm.jpg) |
| 8 | Ordered insert | [08-ordered-insert.jpg](08-ordered-insert.jpg) |
| 9 | Sorted overflow chain insert | [09-sorted-overflow-chain.jpg](09-sorted-overflow-chain.jpg) |
| 10 | Operation pipeline (Part 2 → Part 1) | [10-operation-pipeline.jpg](10-operation-pipeline.jpg) |

To regenerate them after changing a diagram in the README, run `scripts/render_diagrams.sh`. It requires Node.js and Python 3 with Pillow.
