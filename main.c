#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <ncurses.h>
#include <dirent.h>
#include <sys/stat.h>

typedef struct dirent dirent;
typedef struct stat fileStat;
typedef struct record {
  char name[256];
  size_t fileSize;
} record;

void fillRecord(record *rec, fileStat *fs, char name[]) {
  snprintf(rec->name, sizeof(rec->name), "%s", name);
  rec->fileSize = fs->st_size / 1000;
}

int searchDir(char *path, record *list, char **errList, int *errCount) {
  *errCount = 0;
  int found = 0;
  DIR *curr = opendir(path);
  if (curr == NULL)
    return -1;
  dirent *file;
  fileStat fs;
  char filePath[1024];
  while ((file = readdir(curr)) != NULL) {
    snprintf(filePath, sizeof(filePath), "%s/%s", path, file->d_name);
    int ret = stat(filePath, &fs);
    if (ret == 0) {
      record rec;
      fillRecord(&rec, &fs, file->d_name);
      list[found] = rec;
      found++;
    } else {
      errList[*errCount] = strdup(file->d_name);
      (*errCount)++;
    }
  }
  closedir(curr);
  return found;
}

void freeErrList(char **errList, int count) {
  for (int i = 0; i < count; i++) {
    free(errList[i]);
  }
  free(errList);
}

int main(int argc, char *argv[]) {
  initscr();
  char path[] = ".";
  record *list = malloc(sizeof(record) * 128);
  char **errList = malloc(sizeof(char *) * 1024);
  int errCount = 0;
  int numberOfFiles = searchDir(path, list, errList, &errCount);
  printw("%d file(s) found\n", numberOfFiles);
  if (numberOfFiles > 0) {
    for (int i = 0; i < numberOfFiles; i++) {
      printw("Name: %s | Size: %zuKB\n", list[i].name, list[i].fileSize);
    }
    refresh();
  }
  free(list);
  freeErrList(errList, errCount);
  getch();
  endwin();
}


/*
int main(int argc, char *argv[]) {
  initscr();
  printw("Hi.");
  refresh();
  noecho();
  keypad(stdscr, TRUE);
  while (true) {
    int input = getch();
    if (input == 27) {
      printw("Quitting\n");
      refresh();
      endwin();
      return 0;
    }
    printw("%c\n", input);
    refresh();
  }
  endwin();
  return 0;
}
*/

