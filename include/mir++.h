#ifndef MIRPP_H
#define MIRPP_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ============ ОСНОВНЫЕ МАКРОСЫ ============

// Определение класса
#define CLASS(name) \
    typedef struct name name; \
    struct name

// Наследование
#define EXTENDS(base) \
    base base##_parent

// Доступ к родительскому классу
#define SUPER(obj, base) \
    ((base*)(&(obj)->base##_parent))

// Приведение типов
#define CAST(type, obj) \
    ((type*)(obj))

#define CONST_CAST(type, obj) \
    ((const type*)(obj))

// ============ МЕТОДЫ ============

// Объявление метода
#define METHOD(name, ret, ...) \
    ret (*name)(__VA_ARGS__)

// Объявление статического метода
#define STATIC_METHOD(name, ret, ...) \
    ret (*name)(__VA_ARGS__)

// Вызов метода
#define CALL(obj, method, ...) \
    (obj)->method(obj, ##__VA_ARGS__)

// ============ КОНСТРУКТОРЫ/ДЕСТРУКТОРЫ ============

// Создание объекта
#define NEW(type, ...) \
    type##_new(__VA_ARGS__)

// Удаление объекта
#define DELETE(obj) \
    if (obj) { \
        if ((obj)->destroy) (obj)->destroy(obj); \
        free(obj); \
    }

// ============ ВИРТУАЛЬНЫЕ ТАБЛИЦЫ ============

// Объявление виртуальной таблицы
#define VTABLE(name) \
    typedef struct name##_vtable name##_vtable; \
    struct name##_vtable

// Метод виртуальной таблицы
#define VIRTUAL_METHOD(name, ret, ...) \
    ret (*name)(__VA_ARGS__)

// Добавление виртуальной таблицы в класс
#define WITH_VTABLE(name) \
    const name##_vtable* vtable

// Вызов виртуального метода
#define VIRTUAL_CALL(obj, method, ...) \
    (obj)->vtable->method(obj, ##__VA_ARGS__)

// ============ СВОЙСТВА ============

// Геттер/Сеттер
#define PROPERTY(type, name) \
    private: type _##name; \
    public: type get_##name() { return _##name; } \
    void set_##name(type value) { _##name = value; }

// ============ ИНКАПСУЛЯЦИЯ ============

#define private
#define public
#define protected

// ============ ПОЛИМОРФИЗМ ============

// Проверка типа (если есть поле type)
#define IS_TYPE(obj, type) \
    ((obj)->type == type##_TYPE)

// Получение типа
#define TYPE_OF(obj) \
    (obj)->type

// ============ УТИЛИТЫ ============

// Размер класса
#define SIZEOF_CLASS(name) \
    sizeof(struct name)

// Итерация по полям (для отладки)
#define FOREACH_FIELD(obj, field_name) \
    for (int field_name = 0; field_name < sizeof(*(obj))/sizeof(void*); field_name++)

#endif