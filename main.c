#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include <ncurses.h>
#include <dirent.h>
#include <sys/stat.h>

#define WIDTH 50
#define HEIGHT 20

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

void displayFiles(WINDOW *win, record *list, int n, int highlighted) {
  box(win, '#', '=');
  int width, height;
  int recordY = 2;
  getmaxyx(win, width, height);
  mvwprintw(win, 1, width / 2, "%d files detected", n);
  if (n > 0) {
    for (int i = 0; i < n; i++) {
      mvwprintw(win, recordY, width / 2, "Name: %-10.10s | Size: %6zuKB",
                list[i].name, list[i].fileSize);
      recordY++;
    }
    wrefresh(win);
  }
}

void destroyWin(WINDOW *win) {
  wclear(win);
  wrefresh(win);
  delwin(win);
  win = NULL;
}

int main(int argc, char *argv[]) {
  initscr();
  cbreak();
  noecho();
  WINDOW *win;
  win = newwin(HEIGHT, WIDTH, 0, 0);
  int highlighted = 1;
  char path[] = ".";
  record *list = malloc(sizeof(record) * 128);
  char **errList = malloc(sizeof(char *) * 1024);
  int errCount = 0;
  int numberOfFiles = searchDir(path, list, errList, &errCount);
  displayFiles(win, list, numberOfFiles, highlighted);
  free(list);
  freeErrList(errList, errCount);
  wgetch(win);
  destroyWin(win);
  endwin();
}

