# Spec review

Issues found while reviewing the project overview, the Algorithmic Matching
Specifications, the CLOB Specifications and the system diagram. Each item
names the documents that disagree and a proposed resolution.

## Contradictions

1. **Modify and queue priority** (matching spec, "Design Decisions"). One
   sentence says reducing quantity keeps queue position; the next says a
   modification moves the order to the back. *Proposed:* quantity down keeps
   priority; a price change or quantity up loses it. Define what happens when
   `new_total_qty_lots <= filled_lots` (proposed: treat as a cancel).
2. **What changes a subscriber's book.** The diagram (step 15) says only MBO
   updates do, and TRADE is informational. The overview's FPGA section says
   Trade messages update queue state. Applying both counts every fill twice.
   *Proposed:* follow the diagram.
3. **Feed message set.** The overview lists Snapshot, Update and Trade. The
   diagram lists ORDER_ADD, ORDER_CHANGE, ORDER_DELETE and TRADE. Pick one.
4. **Ordering.** The overview says messages are processed "in timestamp and
   sequence number order". The matching spec says sequence alone defines
   ordering and timestamps are informational. *Proposed:* sequence only.
5. **AVL layout** (CLOB spec). "Bids belong to the left subtree and Offers to
   the right" contradicts the later "each side contains an AVL tree". Moot now
   that the code uses one `std::map` per side.
6. **`total_qty_lots`.** Stored in the CLOB spec's node, derived in code.
   *Proposed:* update the spec to say it is derived.
7. **Delivery order of private and public events.** The overview's notes say
   the counterparty hears first over TCP. The diagram (step 17) says there is
   no relative arrival guarantee. Pick one and write it down.

## Gaps

- Request schema is missing `client_request_id` and `time_in_force` (both in
  the diagram), a cancel-scope field, a message header (length, version), byte
  order and packing.
- Cancel by side and mass cancel (sections 4.3 and 4.4) are not written.
- The pseudocode, example messages, AVL operations, CLOB operations, memory
  management and market-data schema sections are headings only, though the
  planning table marks the matching engine and order book "Complete".
- No session model: nothing ends the session or expires DAY orders.
- No price bands or collars, so a market order can sweep the whole book.
- No cancel-on-disconnect, per-session message throttling, or mass-cancel
  message (the FPGA "mass cancel" trigger needs one).
- No recording of the sequenced input stream for exact replay.
- No testing plan. This repo adds invariant checks (`validate()`) and a seeded
  differential test against a reference model; the matching engine needs the
  same.

## Architecture notes for the FPGA phase

- Market data over TCP is hard to handle in FPGA logic. Real exchanges send
  incremental data over UDP multicast and keep TCP for replay and recovery.
  Decide the transport before the C++ build fixes it, or the benchmark
  compares two different systems.
- If strategy, risk and order management stay in software behind PCIe, the
  FPGA's speed barely shows in tick-to-trade time. Consider software arming
  triggers and pre-built orders that the FPGA fires, with hard risk checks in
  hardware.
- The FPGA's book should not copy this CLOB. Top-N aggregated levels in
  registers or block RAM, plus a small hash table for the firm's own orders,
  gives fixed-cycle updates.
- Fix the timestamp points (packet in, book updated, decision, order out) and
  record a feed to replay into both the C++ and FPGA versions.
