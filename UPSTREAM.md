# Upstream Relationship

`m8c-cardputerzero` is an independent CardputerZero client compatible with the
Dirtywave M8 Headless remote-display protocol.

It is informed by and includes selected resources from
[laamaa/m8c](https://github.com/laamaa/m8c), but it does not run or link the
upstream SDL3 application.

## Pinned Reference

- Upstream project: `laamaa/m8c`
- Reference commit: `2f47f10fde57f01b85fee160faf7f82bdf4bf6ee`
- Upstream version at reference: `2.2.4`
- Reference date: 2026-01-21

## Synchronization Policy

- Treat the pinned upstream commit as the protocol and resource baseline.
- Review upstream changes manually before porting them.
- Do not merge upstream application code into the native backend without a
  compatibility review.
- Record every intentional upstream update in this file.
- Builds must remain self-contained and must not require an upstream checkout.
