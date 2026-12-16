# pw-native (Java Binding)

Java 17 JNA binding for `libpw`.

## Prerequisites

- Java 17+
- Maven 3.6+
- Built `libpw.so` / `libpw.dylib` / `pw.dll` (`cmake -B build && cmake --build build`)

## Build & Test

```bash
cd bindings/java
mvn compile
LD_LIBRARY_PATH=../../build mvn exec:java -Dexec.mainClass="com.pw.TestPw"
```

## Usage

```java
import com.pw.Pw;

String version = Pw.version();
String password = Pw.generate(16);
String pin = Pw.generate(6, Pw.PW_FLAG_PIN);
double bits = Pw.entropy(16, Pw.PW_FLAG_NONE);

Pw.Generator gen = new Pw.Generator(32, true, false, false);
String custom = gen.generate();
```
