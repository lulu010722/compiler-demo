// Test program for our DSL compiler

func add(x: int, y: int): int {
    return x + y
}

func main(): int {
    var a: int = 10
    var b: int = 20
    var result: int = add(a, b)
    return 0
}
