#define _POSIX_C_SOURCE 200809L /* getopt, fileno, isatty */

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>
#include <limits.h>
#include <stdbool.h>

/* functions <<< */
void printHelp(void)
{
   printf("USAGE: concat [-vhplwne] [-s <sep>] [-g <num>] [-S <sep>] [file]\n");
   printf("\n");
   printf("OPTIONS:\n");
   printf("  -p        concat lines per paragraph, empty lines are kept\n");
   printf("  -s <sep>  optional separator string\n");
   printf("  -g <num>  add group separator string after <num> of lines\n");
   printf("  -S <sep>  optional group separator string (default is newline), used with -g and -p\n");
   printf("  -e        interpret some few escape sequences (\\\\,\\t,\\n)\n");
   printf("  -l        remove empty lines\n");
   printf("  -w        remove leading whitespaces\n");
   printf("  -n        do not output the trailing newline\n");
   printf("  -v        print version info\n");
   printf("  -h        print help text\n");
   printf("\n");
}

void printUsage(void)
{
   fprintf(stderr, "USAGE: concat [-vhplwne] [-s <sep>] [-g <num>] [-S <sep>] [file]\n");
   fprintf(stderr, "run 'concat -h' for more information\n");
}

void printVersion(void)
{
   printf("VERSION: 0.3\n");
}

void replEscSeq(char *str)
{
   unsigned long rd = 0u;
   unsigned long wr = 0u;
   unsigned long n  = strlen(str);
   bool bslash      = false;

   for(rd = 0u; rd <= n ; rd++)
   {
      if(bslash)
      {
         switch(str[rd])
         {
            case '\\':
               {
                  str[wr] = '\\';
                  wr++;
                  break;
               }
            case 't':
               {
                  str[wr] = '\t';
                  wr++;
                  break;
               }
            case 'n':
               {
                  str[wr] = '\n';
                  wr++;
                  break;
               }
            default:
               {
                  str[wr] = '\\';
                  wr++;
                  str[wr] = str[rd];
                  wr++;
                  break;
               }
         }
         bslash = false;
      }
      else
      {
         if(str[rd] == '\\')
         {
            bslash = true;
         }
         else
         {
            str[wr] = str[rd];
            wr++;
         }
      }
   }
}

/* >>> */

int main(int argc, char * const argv[])
{
   
   char noSep[]         = "";   /* arrays, because replEscSeq writes to them */
   char defaultGrpSep[] = "\n";
   char *separator      = noSep;
   char *groupsep       = defaultGrpSep;
   char *end            = NULL;
   long value           = 0;
   FILE* input          = stdin;
   bool version         = false;
   bool help            = false;
   bool sep             = false;
   bool escape          = false;
   bool newline         = true; /* at start of a line */
   bool paragraphs      = false;
   bool inParagraph     = false; /* text printed since the last empty line */
   bool printLf         = false; /* line feed pending, like printSep */
   bool printSep        = false;
   bool printGrpSep     = false;
   bool emptylines      = false;
   bool whitespaces     = false;
   bool addlf           = true;
   int  groupsize       = 0;
   int  groupcount      = 0;
   int  opt;
   int  character;

   while((opt = getopt(argc, argv, ":vhplwneg:s:S:")) != -1) /* <<< */
   {
      switch(opt)
      {
         case 'v':
            {
               version = true;
               break;
            }
         case 'h':
            {
               help = true;
               break;
            }
         case 'p':
            {
               paragraphs = true;
               break;
            }
         case 'l':
            {
               emptylines = true;
               break;
            }
         case 'w':
            {
               whitespaces = true;
               break;
            }
         case 'n':
            {
               addlf = false;
               break;
            }
         case 'e':
            {
               escape = true;
               break;
            }
         case 'g':
            {
               value = strtol(optarg, &end, 10);
               if((*end != '\0') || (value < 1) || (value > INT_MAX))
               {
                  fprintf(stderr, "concat error: invalid group size '%s'\n", optarg);
                  return 11;
               }
               groupsize = (int)value;
               break;
            }
         case 's':
            {
               separator = optarg;
               sep = true;
               break;
            }
         case 'S':
            {
               groupsep = optarg;
               break;
            }
         case ':':
            {
               if( optopt == 's' )
               {
                  fprintf(stderr, "concat error: option -s (separator) needs a string value\n");
                  return 6;
               }
               else if( optopt == 'S' )
               {
                  fprintf(stderr, "concat error: option -S (group separator) needs a string value\n");
                  return 7;
               }
               else if( optopt == 'g' )
               {
                  fprintf(stderr, "concat error: option -g (groupsize) needs an integer value\n");
                  return 8;
               }
               break;
            }
         case '?':
            {
               fprintf(stderr, "concat error: unknown option => '%c'\n", optopt);
               return 1;
               break;
            }
      }
   } /* >>> */

   if(help)
   {
      printHelp();
      return 0;
   }

   if(version)
   {
      printVersion();
      return 0;
   }

   if(paragraphs && groupsize)
   {
      fprintf(stderr, "concat error: options -p and -g cannot be used together\n");
      return 5;
   }

   if(escape)
   {
      replEscSeq(separator);
      replEscSeq(groupsep);
   }

   if((argc - optind) > 1)
   {
      fprintf(stderr, "concat error: too many arguments\n");
      printUsage();
      return 3;
   }

   if((argc - optind) == 1) /* file given, '-' means stdin */
   {
      if(strcmp(argv[optind], "-") != 0)
      {
         input = fopen(argv[optind], "r");
         if(!input)
         {
            fprintf(stderr, "concat error: could not open file '%s': %s\n", argv[optind], strerror(errno));
            return 4;
         }
      }
   }
   else if(isatty(fileno(stdin))) /* no file and nothing piped or redirected */
   {
      fprintf(stderr, "concat error: too few arguments\n");
      printUsage();
      return 2;
   }

   while((character = fgetc(input)) != EOF)
   {
      /* skip removed characters first, so that they don't trigger a pending separator */
      if(newline)
      {
         if(whitespaces && ((character == ' ') || (character == '\t')))
         {
            continue;
         }

         if(paragraphs && (character == '\n')) /* empty line */
         {
            if(inParagraph) /* end the paragraph with the group separator, like -g */
            {
               printGrpSep = true;
               inParagraph = false;
            }

            if(!emptylines) /* the empty line is an output line of its own */
            {
               if(printGrpSep)
               {
                  fputs(groupsep, stdout);
                  printGrpSep = false;
               }

               if(printLf)
               {
                  fputc('\n', stdout);
               }
               printLf = true;
            }

            printSep = false; /* no separator across paragraphs */
            continue;
         }

         if(emptylines && (character == '\n'))
         {
            continue;
         }
      }

      if(printLf)
      {
         fputc('\n', stdout);
         printLf = false;
      }

      if(printSep)
      {
         fputs(separator, stdout);
         printSep = false;
      }

      if(printGrpSep)
      {
         fputs(groupsep, stdout);
         printGrpSep = false;
      }

      if(character == '\n')
      {
         newline = true;

         if(groupsize)
         {
            groupcount++;
            if(groupcount == groupsize)
            {
               printGrpSep = true;
               groupcount = 0;
               continue;
            }
         }

         if(sep)
         {
            printSep = true;
         }
      }
      else
      {
         newline = false;
         inParagraph = true;
         fputc(character, stdout);
      }
   }

   if(ferror(input))
   {
      fprintf(stderr, "concat error: could not read input: %s\n", strerror(errno));
      return 9;
   }

   if(addlf) /* add line feed to output */
   {
      fputc('\n', stdout);
   }

   if((fflush(stdout) == EOF) || ferror(stdout))
   {
      fprintf(stderr, "concat error: could not write output\n");
      return 10;
   }

   if(input != stdin)
   {
      fclose(input);
   }

   return 0;
}

/* vim: fmr=<<<,>>> fdm=marker
 */
