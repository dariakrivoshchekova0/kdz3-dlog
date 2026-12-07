# kdz3-dlog

Сборка проекта
```
cmake -S . -B build-debug -DCMAKE_BUILD_TYPE=Debug && cmake --build build-debug -j
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release && cmake --build build-release -j
```

Запуск программы
```
./build-debug/demo
./build-release/demo
```