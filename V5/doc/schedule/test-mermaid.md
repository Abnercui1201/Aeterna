# Mermaid Test File

## Test 1: Simple Flowchart

```mermaid
flowchart TD
    A[Start] --> B[Process]
    B --> C[End]
```

## Test 2: Simple Class Diagram

```mermaid
classDiagram
    class Person {
        +name: string
        +age: int
        +sayHello() void
    }
```

## Test 3: Simple Sequence Diagram

```mermaid
sequenceDiagram
    participant A as Alice
    participant B as Bob
    A->>B: Hello Bob
    B-->>A: Hello Alice
```

## Test 4: Simple Graph

```mermaid
graph LR
    A --> B
    B --> C
    C --> A
```

## Test 5: Simple Pie Chart

```mermaid
pie
    title Test Pie Chart
    "Apples" : 45
    "Bananas" : 30
    "Cherries" : 25
```
