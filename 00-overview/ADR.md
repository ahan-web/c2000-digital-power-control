# ADR 00 — Read three paths independently

Accepted for this reading guide.

## Context

A host reply, a new compare value and a stop request can all be visible without any evidence that current changed. Static review supports different authors and readers of these events. A recollection supplies only the broad power-stage description.

## Decision

Organize the series around a sample, a command and a stop. Label every crossing by the evidence available there. Reserve separate articles for sign, sample identity, adoption and output timing. Use 15 as the point where the command and control paths meet.

## Alternatives

A source-tree tour is cheaper to maintain but splits one event across many directories. A single timeline would be easier to skim and would imply a shared measured clock that we lack.

## Cost and review trigger

The reader must sometimes follow two paths and compare identifiers manually. Revisit if synchronized captures with a documented clock relationship, build provenance and circuit evidence become available. Preserve source observations separately even then.

[Article](ARTICLE.md) · [Guide](README.md)
