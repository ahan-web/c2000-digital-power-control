# Require a shared capture before joining fields

**Status** · Adopted for the host exercise only.

## Evidence and scope

Live CCS observation is a recollection. The probe model, running access mode, actual interrupt service and refresh period are unknown. The exercise uses synthetic record identifiers.

## Decision

Use the display for trends and a sequence of coherent records for ordering. Reject a join across capture slots even when a paused foreground shows the same count. Preserve peripheral progress independently.

## Alternatives and costs

Polling more frequently can still alias a short event and may increase debug traffic. A bounded ring consumes RAM and time, needs a publication protocol and can overwrite an earlier event. Pausing everything would change the experiment even if every peripheral cooperated.

## When to revisit

Revisit if hardware capture offers a shared timestamp or buffering, if instrumentation disturbs the deadline, or if registers have destructive read behavior. A timestamp without defined capture semantics is insufficient.

See the [replay](README.md) and the [article with sources](ARTICLE.md).
