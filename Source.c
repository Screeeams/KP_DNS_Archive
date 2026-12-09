#define _CRT_SECURE_NO_DEPRECATE﻿
#include <stdio.h>
#include <stdlib.h>
#include <locale.h>
#include <math.h>
#include <string.h>
#define MAX_EVENTS 120
#define ARCHIVE_TIME_LIMIT 60
#define ARCHIVE_COUNT_LIMIT 100
#define ARCHIVE_FILL_PERCENT 90
#define DUPLICATE_TIME_WINDOW 10
#define MINUTES_IN_DAY 1440
typedef struct {
	int h;
	int m;
	int node;
	int requests;
	int failures;
} Event;
int parseEvent(const char* line, Event* e);
int addEvent(Event buffer[], int* count, const Event* e, int max_events);
int to_minutes(int h, int m);
int is_duplicate(Event a, Event b);
int filter_duplicates(Event buffer[], int* count, const Event new_events[], int new_count, int max_events);
int readEventsFromFile(const char* filename, Event events[], int max_events);
int shouldArchive(Event buffer[], int count, int max_events);
int writeArchive(const char* filename, const Event archive[], int count); 
int main() {
    Event buffer[MAX_EVENTS];
	int count = 0;
	int choice = 0;
	int total_received = 0;
	int total_before_filter = 0;
	int total_duplicates = 0;
	int total_archived = 0;
	setlocale(LC_ALL, "RUS");
	printf("\tЗдравствуй, пользователь!\n");
	printf("Данная программа создана студентом первого курса ВГТУ ФИТКБ бТИИ-261 Серебряковым А.Г.\n");
	printf("для формирования и анализа архива событий DNS-сервера (фильтрация дубликатов и архивация по регламенту)\n");
	while (choice != 6) {
		printf("============= Главное меню =================\n");
		printf("1. Загрузить события из файла\n");
		printf("2. Ввести событие вручную с клавиатуры\n");
		printf("3. Показать текущий буфер и статус регламента\n");
		printf("4. Показать статистику обработки\n");
		printf("5. Просмотреть файл архива\n");
		printf("6. Выход из программы\n");
		printf("Для продолжения введите номер команды: \n");
		if (scanf_s("%d", &choice) != 1) {
			choice = 0;
		}
		while (getchar() != '\n');
		switch (choice) {
		case 1:
			printf("Введите имя файла для чтения (например, events.txt): \n");
			char filename[100];
			if (fgets(filename, sizeof(filename), stdin) == NULL) {
				break;
			}
			filename[strcspn(filename, "\n")] = '\0';
			FILE* file = fopen(filename, "r");
			if (file == NULL) {
				printf("Ошибка чтения файла\n");
				break;
			}
			char string[100];
			int good_strings = 0;
			int skip_strings = 0;
			while (fgets(string, sizeof(string), file) != NULL) {
				if (count >= MAX_EVENTS) {
					printf("Буфер заполнен\n");
					break;
				}
				Event temp;
				if (parseEvent(string, &temp) == 0) {
					skip_strings++;
					continue;
				}
				addEvent(buffer, &count, &temp, MAX_EVENTS);
				total_received++;
				good_strings++;
				if (shouldArchive(buffer, count, MAX_EVENTS) == 1) {
					Event clean[MAX_EVENTS];
					int clean_count = 0;
					filter_duplicates(buffer, &count, clean, &clean_count, MAX_EVENTS);
					total_before_filter += count;
					total_duplicates += (count - clean_count);
					total_archived += clean_count;
					if (writeArchive("Archive.txt", clean, clean_count) == 0) {
						printf("Успешная архивация!\n");
						count = 0;
					}
					else {
						printf("Ошибка архивации!\n");
					}
				}
			}
			fclose(file);
			printf("Всего записалось логов: %d, Сколько отброшено: %d\n", good_strings, skip_strings);
			break;
		case 2:
			if (count >= MAX_EVENTS) {
				printf("Буфер заполнен.\n");
			}
			if (count < MAX_EVENTS) {
				char arr[100];
				printf("Введите строку в формате: ЧЧ:ММ УЗЕЛ ЗАПРОСЫ СБОИ(10:15 1 250 0)\n");
				if (fgets(arr, sizeof(arr), stdin) == NULL) {
					break;
				}
				Event temp;
				if (parseEvent(arr, &temp) == 0) {
					printf("Ошибка формата, лог не добавлен\n");
					break;
				}
				addEvent(buffer, &count, &temp, MAX_EVENTS);
				total_received++;
				printf("Событие добавлено!\n");
				if (shouldArchive(buffer, count, MAX_EVENTS) == 0) {
					printf("Условие архивации(2 из 3) еще не сработало, событие остается в буфере\n");
					break;
				}
				Event clean[MAX_EVENTS];
				int clean_count = 0;
				filter_duplicates(buffer, &count, clean, &clean_count, MAX_EVENTS);
				total_before_filter += count;
				total_duplicates += (count - clean_count);
				total_archived += clean_count;
				if (writeArchive("Archive.txt", clean, clean_count) == 0) {
					printf("Успешная архивация!\n");
					count = 0;
				}
				else {
					printf("Ошибка архивации!\n");
				}
			}
			break;
		case 3:
			if (count == 0) {
				printf("Буфер пуст.\n");
				break;
			}
			if (count != 0) {
				for (int i = 0; i < count; i++) {
					printf("|Время:%02d:%02d|Узел:%d|Запросы:%d|Сбои:%d|\n", buffer[i].h, buffer[i].m, buffer[i].node, buffer[i].requests, buffer[i].failures);
				}
				int time_differents1 = to_minutes(buffer[count - 1].h, buffer[count - 1].m);
				int time_differents2 = to_minutes(buffer[0].h, buffer[0].m);
				int time_differents3 = time_differents1 - time_differents2;
				if (time_differents3 < 0) {
					time_differents3 += MINUTES_IN_DAY;
				}
				printf("Разница во времени между последним и первым логом: %d минут, пороговое значение времени: %d\n", time_differents3, ARCHIVE_TIME_LIMIT);
				printf("Текущее количество записей: %d, пороговое количество: %d\n", count, ARCHIVE_COUNT_LIMIT);
				printf("Процент заполнения буфера: %d%%, константный процент: %d%%\n", (count * 100) / MAX_EVENTS, ARCHIVE_FILL_PERCENT);
			}
			break;
		case 4:
			printf("Сколько всего корректных сообщений поступило: %d\n", total_received);
			printf("Сколько записей находилось в буфере до очистки: %d\n", total_before_filter);
			printf("Сколько записей было отсеяно как дубликаты: %d\n", total_duplicates);
			printf("Сколько уникальных записей в итоге ушло в файл архива: %d\n", total_archived);
			break;
		case 5:
			printf("========Содержимое файла========\n");
			char line[100];
			int lines_read = 0;
			FILE* archive_file = fopen("Archive.txt", "r");
			if (archive_file == NULL) {
				printf("Ошибка чтения.\n");
				break;
			}
			while (fgets(line, sizeof(line), archive_file) != NULL) {
				printf("%s", line);
				lines_read++;
			}
			if (lines_read == 0){
				printf("Архив пуст\n");
			}
			else {
				printf("Всего строк в архиве: %d", lines_read);
			}
			fclose(archive_file);
			break;
		case 6:
			printf("Завершение работы программы\n");
			break;
		default:
			printf("Неккоректная команда, введите цифру от 1 до 6!\n");
		}
	}
	return 0;
}
int parseEvent(const char* line, Event* e) {
	int parsed = sscanf(line, "%d:%d %d %d %d", &e->h, &e->m, &e->node, &e->requests, &e->failures);
		if (parsed == 5 && e->h >= 0 && e->h < 24 && e->m >= 0 && e->m < 60 && e->node >= 0 && e->requests >= 0 && e->failures >= 0) {
			return 1;
		}
		else {
			return 0;
		}
}
int addEvent(Event buffer[], int* count, const Event* e, int max_events) {
	if (*count >= max_events) {
		return 0;
	}
	buffer[*count] = *e;
	(*count)++;
	return 1;
}
int to_minutes(int h, int m) {
	int mh = h * 60 + m;
	return mh;
}
int is_duplicate(Event a, Event b) {
	int diff = abs(to_minutes(a.h, a.m) - to_minutes(b.h, b.m));
	if (diff > MINUTES_IN_DAY / 2) {
		diff = MINUTES_IN_DAY - diff;
	}
	if (a.node == b.node && a.requests == b.requests && diff <= DUPLICATE_TIME_WINDOW) {
		return 1;
	}
	else {
		return 0;
	}
}
int filter_duplicates(Event buffer[], int* count, const Event new_events[], int new_count, int max_events) {
	int dup_count = 0;
	for (int i = 0; i < new_count; i++) {
		int is_dub = 0;
		for (int j = 0; j < *count ; j++) {
			if (is_duplicate(buffer[j], new_events[i]) == 1) {
				is_dub = 1;
				break;
			}
		}
		if (is_dub == 1) {
			dup_count++;
		}
		else {
			addEvent(buffer, count, &new_events[i], max_events);
		}
	}
	return dup_count;
}
int readEventsFromFile(const char* filename, Event events[], int max_events) {
	int count = 0;
	char line[256];
	FILE* f = fopen(filename, "r");
	if (f == NULL) {
		return -1;
	}
	while(fgets(line, sizeof(line), f)!= NULL ) {
		if (count == max_events) {
			break;
		}
		if (parseEvent(line, &events[count]) == 1) {
			count++;
		}
		
	}
	fclose(f);
	return count;

}
int shouldArchive(Event buffer[], int count, int max_events){
	int minutes;
	int count1 = 0;
	if (count == 0) {
		return 0;
	}
	minutes = to_minutes(buffer[count - 1].h, buffer[count - 1].m) - to_minutes(buffer[0].h, buffer[0].m);
	
	if(minutes < 0){
		minutes = minutes + MINUTES_IN_DAY;
	}
	if (minutes >= ARCHIVE_COUNT_LIMIT) {
		count1++;
	}
	if (count >= ARCHIVE_COUNT_LIMIT) {
		count1++;
	}
	if (count * 100 >= max_events * ARCHIVE_FILL_PERCENT) {
		count1++;
	}
	if (count1 >= 2) {
		return 1;
	}
	else {
		return 0;
	}


}
int writeArchive(const char* filename, const Event archive[], int count) {
	FILE* f = fopen(filename, "a");
	if (f == NULL) {
		return -1;
	}
	for (int i = 0; i < count; i++) {
		fprintf(f, "%02d:%02d %d %d %d\n", archive[i].h, archive[i].m, archive[i].node, archive[i].requests, archive[i].failures);
	}
	fclose(f);
	return 0;
}


