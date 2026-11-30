# Design Decisions

This document records important technical decisions made during the development of the project.

## Decision Log

### Decision 001 — Project Language

**Lenguaje:** 
Use C++ for the implementation.

**Reason:**
C++ provides control over memory management and data structures, making it suitable for exploring performance-oriented software.

---

### Future Decisions

Decisions that still need to be investigated:

- How should orders be represented?
- Which data structures should be used for the buy and sell sides?
- How should orders with the same price be prioritized?
- How should order cancellation work?
- How should the matching engine handle partial executions?
- How will performance be measured?
