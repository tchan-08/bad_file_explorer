#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <ncurses.h>
#include <dirent.h>
#include <sys/stat.h>

#define WIDTH 50
#define HEIGHT 20

#define RECORD_LIST_START_ROW 4
#define RECORDS_PER_PAGE 12

#define ENTER_KEY 10
#define ESCAPE_KEY 27

typedef struct dirent dirent;
typedef struct stat fileStat;

typedef struct record {
  char name[256];
  size_t fileSize;
  time_t last_access;
  time_t last_mod;
  mode_t permission_bit;
} record;

char *parsePermissionBits(char *res, mode_t permission_bit) {
  mode_t masked =
      permission_bit & 00000777; // octal mask for last 3 octal digits
  int index = 0;
  if (masked & S_IRUSR) {
    res[index] = 'r';
  } else {
    res[index] = '-';
  }
  index++;
  if (masked & S_IWUSR) {
    res[index] = 'w';
  } else {
    res[index] = '-';
  }
  index++;
  if (masked & S_IXUSR) {
    res[index] = 'x';
  } else {
    res[index] = '-';
  }
  index++;
  if (masked & S_IRGRP) {
    res[index] = 'r';
  } else {
    res[index] = '-';
  }
  index++;
  if (masked & S_IWGRP) {
    res[index] = 'w';
  } else {
    res[index] = '-';
  }
  index++;
  if (masked & S_IXGRP) {
    res[index] = 'x';
  } else {
    res[index] = '-';
  }
  index++;
  if (masked & S_IROTH) {
    res[index] = 'r';
  } else {
    res[index] = '-';
  }
  index++;
  if (masked & S_IWOTH) {
    res[index] = 'w';
  } else {
    res[index] = '-';
  }
  index++;
  if (masked & S_IXOTH) {
    res[index] = 'x';
  } else {
    res[index] = '-';
  }
  index++;
  res[index] = '\0';
  return res;
}

void fillRecord(record *rec, fileStat *fs, char name[]) {
  snprintf(rec->name, sizeof(rec->name), "%s", name);
  rec->fileSize = fs->st_size / 1000;
  rec->last_access = fs->st_atime;
  rec->last_mod = fs->st_mtime;
  rec->permission_bit = fs->st_mode;
}

int searchDir(char *path, record *list) {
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
    }
  }
  closedir(curr);
  return found;
}

int clamp(int lb, int x, int ub) {
  if (x < lb) {
    x = lb;
  } else if (x > ub) {
    x = ub;
  }
  return x;
}

void displayMenu(WINDOW *win, record *list, int n, int highlighted, char *path,
                 int currFirstRec, int page) {
  box(win, '#', '=');
  int width, height;
  int recordY = 5;
  getmaxyx(win, width, height);
  mvwprintw(win, 1, width / 4, "F1 to search");
  if (n > 0) {
    wattron(win, A_REVERSE);
    wattroff(win, A_REVERSE);
    mvwprintw(win, 3, (width / 4) * 3, "Current directory: %s", path);
    mvwprintw(win, 3, width / 4, "Page %d", page + 1);
    mvwprintw(win, RECORD_LIST_START_ROW, width / 2, "%d files detected",
              clamp(0, n, n));
    for (int i = currFirstRec; i < n && i < currFirstRec + RECORDS_PER_PAGE; i++) {
      if (i == highlighted - 1) {
        wattron(win, A_REVERSE);
        mvwprintw(win, recordY, width / 2, "Name: %-10.10s | Size: %6zuKB",
                  list[i].name, list[i].fileSize);
        wattroff(win, A_REVERSE);
      } else {
           mvwprintw(win, recordY, width / 2, "Name: %-10.10s | Size: %6zuKB",
              list[i].name, list[i].fileSize);
      }
      recordY++;
    }
  }
  wrefresh(win);
}

void destroyWin(WINDOW *win) {
  wclear(win);
  wrefresh(win);
  delwin(win);
  win = NULL;
}

void fillContext(WINDOW *context, record *record) {
  box(context, '#', '=');
  mvwprintw(context, 1, 5, "Record name: %s", record->name);
  mvwprintw(context, 3, WIDTH / 4, "File size: %zuKB", record->fileSize);
  char res[10] = {0};
  mvwprintw(context, 5, WIDTH / 4, "Permissions: %s",
            parsePermissionBits(res, record->permission_bit));
}

void menu(WINDOW *win, WINDOW *context, record *list, char *path, bool *contextOpen) {
  int highlighted = 0;
  int n = searchDir(path, list);
  int currFirstRec = 0;
  int page = 0;
  displayMenu(win, list, n, highlighted, path, currFirstRec, page);
  int curr = 0;
  bool selecting = true;
  while (selecting) {
    curr = wgetch(win);
    switch (curr) {
    case KEY_F(1):
      bool valid = false;
      while (!valid) {
        mvwprintw(win, 2, 2, "Searching: %-34s", "");
        echo();
        curs_set(1);
        mvwgetnstr(win, 2, 13, path, 127);
        n = searchDir(path, list);
        if (n > 0) {
          valid = true;
        }
      }
      currFirstRec = 0;
      highlighted = 1;
      noecho();
      curs_set(0);
      break;
    case KEY_UP:
      if (highlighted > 1) {
        if (highlighted <= currFirstRec + 1) {
          currFirstRec -= RECORDS_PER_PAGE;
          page--;
        }
        highlighted--;
      }
      break;
    case KEY_DOWN:
      if (highlighted < n) {
        if (highlighted >= currFirstRec + RECORDS_PER_PAGE) {
          currFirstRec += RECORDS_PER_PAGE;
          page++;
        }
        highlighted++;
      }
      break;
    case ENTER_KEY:
      *contextOpen = !(*contextOpen);
      break;
    case ESCAPE_KEY:
      selecting = false;
      break;
    }
    if (!selecting) return;
    if (*contextOpen && context == NULL) {
      context = newwin(HEIGHT, WIDTH, 0, WIDTH + 1);
      fillContext(context, &list[highlighted - 1]);
      wrefresh(context);
    } else if (!(*contextOpen) && context != NULL) {
      destroyWin(context);
      context = NULL;
    }
    wclear(win);
    displayMenu(win, list, n, highlighted, path, currFirstRec, page);
  }
}

int main(int argc, char *argv[]) {
  initscr();
  cbreak();
  noecho();
  WINDOW *win;
  WINDOW *context;
  win = newwin(HEIGHT, WIDTH, 0, 0);
  keypad(win, TRUE);
  curs_set(0);
  char *path = realpath(".", NULL);
  record *list = malloc(sizeof(record) * 128);
  bool contextOpen = false;
  menu(win, context, list, path, &contextOpen);
  free(list);
  free(path);
  destroyWin(win);
  if (context != NULL)
    destroyWin(context);
  endwin();
  clear();
}

