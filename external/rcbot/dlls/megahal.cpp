/*
 *    This file is part of RCBot.
 *
 *    RCBot by Paul Murphy adapted from botman's template 3.
 *
 *    RCBot is free software; you can redistribute it and/or modify it
 *    under the terms of the GNU General Public License as published by the
 *    Free Software Foundation; either version 2 of the License, or (at
 *    your option) any later version.
 *
 *    RCBot is distributed in the hope that it will be useful, but
 *    WITHOUT ANY WARRANTY; without even the implied warranty of
 *    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 *    General Public License for more details.
 *
 *    You should have received a copy of the GNU General Public License
 *    along with RCBot; if not, write to the Free Software Foundation,
 *    Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 *    In addition, as a special exception, the author gives permission to
 *    link the code of this program with the Half-Life Game Engine ("HL
 *    Engine") and Modified Game Libraries ("MODs") developed by Valve,
 *    L.L.C ("Valve").  You must obey the GNU General Public License in all
 *    respects for all of the code used other than the HL Engine and MODs
 *    from Valve.  If you modify this file, you may extend this exception
 *    to your version of the file, but you are not obligated to do so.  If
 *    you do not wish to do so, delete this exception statement from your
 *    version.
 *
 */











#include "extdll.h"

#ifndef RCBOT_META_BUILD
#include "util.h"
#include "cbase.h"
#else
#include "h_export_meta.h"
#include "meta_api.h"
#endif

#include "bot_const.h"
#include "bot.h"

#include "megahal.h"

extern char* g_argv;
extern CBotGlobals gBotGlobals;

const char* name_in_msg = "%n";







#ifdef _WIN32
#define strdup _strdup
#endif

void BotChatReply(CBot* pBot, char* szMsg, edict_t* pSender, char* szReplyMsg)
{

	if (!szMsg || !*szMsg)
		return;

	if (gBotGlobals.IsConfigSettingOn(BOT_CONFIG_CHATTING) && pSender != pBot->m_pEdict)
	{
		const size_t iNameLength = std::strlen(pBot->m_szBotName);
		char* szName = new char[sizeof(char) * (iNameLength + 1)];
		RemoveNameTags(pBot->m_szBotName, szName);
		szName[iNameLength] = 0;


		strlow(szMsg);
		strlow(szName);

		const char* szNamePos = std::strstr(szMsg, szName);
		const bool bNameInMsg = szNamePos != nullptr;

		const size_t iSenderNameLength = std::strlen(STRING(pSender->v.netname));
		char* szSenderName = new char[sizeof(char) * (iSenderNameLength + 1)];
		RemoveNameTags(STRING(pSender->v.netname), szSenderName);
		szSenderName[iSenderNameLength] = 0;







		if (bNameInMsg)
		{
			BotFunc_FillString(szMsg, szName, name_in_msg, std::strlen(szMsg));
		}

		HAL_MakeWords(szMsg, pBot->m_Profile.m_HAL->input_words);

		const CClient* pClient = gBotGlobals.m_Clients.GetClientByEdict(pSender);
		const int iRep = pBot->m_Profile.m_Rep.GetClientRep(pClient);

		if (gBotGlobals.m_iBotChatReplyPercent && (RANDOM_LONG(0, 100) < gBotGlobals.m_iBotChatReplyPercent && (!
			gBotGlobals.IsConfigSettingOn(BOT_CONFIG_REAL_MODE) ||
			RANDOM_LONG(BOT_MIN_REP, BOT_MAX_REP) < iRep) ||
			bNameInMsg || UTIL_GetNumClients(false) == 2))
		{
			pBot->m_MegaHALTalkEdict = pSender;

			BotHALGenerateReply(pBot, szReplyMsg);

			BotFunc_FillString(szReplyMsg, name_in_msg, szSenderName, BOT_CHAT_MESSAGE_LENGTH);

			if (std::strcmp(szReplyMsg, szMsg) != 0)
				strlow(szReplyMsg);
			else
				szReplyMsg[0] = 0;
		}

		if (!gBotGlobals.IsConfigSettingOn(BOT_CONFIG_CHAT_DONT_LEARN) && UTIL_GetBotPointer(pSender) == nullptr)
			HAL_Learn(pBot->m_Profile.m_HAL->bot_model, pBot->m_Profile.m_HAL->input_words);

		delete[] szName;
		delete[] szSenderName;

		szName = nullptr;
		szSenderName = nullptr;
	}
}
void HumanizeString(char* string)
{
	constexpr int drop_percent = 1;
	constexpr int swap_percent = 1;
	constexpr int capitalise_percent = 1;
	constexpr int lower_percent = 2;

	size_t length = std::strlen(string);
	unsigned i = 0;
	unsigned n = 0;
	unsigned rand;

	while (i < length)
	{
		if (i + 1 < length && RANDOM_LONG(0, 100) < swap_percent)
		{
			const char temp = string[i];

			string[i] = string[i + 1];

			string[i + 1] = temp;

			i += 2;
			continue;
		}

		if ((rand = RANDOM_LONG(0, 100)) < drop_percent ||
			(string[n] < '0' && string[n] > '9' && rand < drop_percent * 2))
		{
			n = i;

			while (n < length - 1)
			{
				string[n] = string[n + 1];
				n++;
			}

			string[--length] = 0;

			i++;
			continue;
		}

		if (!isupper(string[i]) && (i == 0 || string[i - 1] == ' '))
		{
			if (RANDOM_LONG(0, 100) < capitalise_percent * 2)
				string[i] = toupper(string[i]);
		}

		if (isupper(string[i]) && RANDOM_LONG(0, 100) < lower_percent)
			string[i] = tolower(string[i]);

		i++;
	}
}

void RemoveNameTags(const char* in_string, char* out_string)
{
	unsigned i = 0;
	int n = 0;

	out_string[0] = 0;

	int tag_size = 0;
	bool space_allowed = false;

	if (in_string == nullptr)
		return;

	const size_t length = std::strlen(in_string);

	if (length > 127)
	{
		if (gBotGlobals.m_iDebugLevels & BOT_DEBUG_THINK_LEVEL)
			ALERT(at_console, "Error : RemoveNameTags(): Input netname is too long!\n");

		return;
	}

	bool inside_tag = false;

	while (i < length)
	{
		char current_char;

		if (inside_tag)
		{
			if (i + 1 < length && in_string[i] == '=' && in_string[i + i] == '-')
			{
				inside_tag = false;
				i += 2;
				continue;
			}
			if (in_string[i] == ')' || in_string[i] == ']' || in_string[i] == '}')
			{

				inside_tag = false;


				i++;

				continue;
			}
			tag_size++;
			i++;
			continue;
		}

		if (isalnum(in_string[i]))
		{
			current_char = in_string[i];

			space_allowed = true;
		}
		else if (in_string[i] == '(' || in_string[i] == '[' || in_string[i] == '{')
		{
			inside_tag = true;
			char tag_start = in_string[i];
			tag_size = 0;
			i++;
			continue;
		}
		else if (i + 1 < length && in_string[i] == '-' && in_string[i + i] == '=')
		{
			inside_tag = true;

			i += 2;
			continue;
		}
		else
		{
			if (space_allowed)
			{
				current_char = ' ';
				space_allowed = false;
			}
			else
			{
				i++;
				continue;
			}
		}

		switch (current_char)
		{
		case '5':
			current_char = 's';
			break;
		case '0':
			current_char = 'o';
			break;
		case '7':
			current_char = 't';
			break;
		case '3':
			current_char = 'e';
			break;
		case '1':
			current_char = 'i';
			break;
		case '4':
			current_char = 'a';
			break;
		}

		tag_size = 0;
		out_string[n] = current_char;
		n++;

		i++;
	}

	if (out_string[0] != 0)
	{
		out_string[n] = 0;

		n--;

		while (n > 0 && out_string[n] == ' ')
			out_string[n--] = 0;
	}

	if (out_string[0] == 0)
		std::strcpy(out_string, in_string);

	strlow(out_string);















}

void BotHALGenerateReply(CBot* pBot, char* output)
{

	static char* output_template = nullptr;
	int length = 1;
	int i, j;

	if (output_template == nullptr)
	{
		output_template = static_cast<char*>(std::malloc(sizeof(char)));

		if (output_template == nullptr)
			BotMessage(nullptr, 1, "HAL: BotHALGenerateReply() unable to allocate output\n");
	}

	output_template[0] = 0;

	HAL_DICTIONARY* keywords = BotHALMakeKeywords(pBot, pBot->m_Profile.m_HAL->input_words);
	const HAL_DICTIONARY* replywords = BotHALBuildReplyDictionary(pBot, keywords);

	const int last_entry = pBot->m_Profile.m_HAL->input_words->size - 1;
	const int last_character = pBot->m_Profile.m_HAL->input_words->entry[last_entry].length - 1;

	if (pBot->m_Profile.m_HAL->input_words->entry[last_entry].word[last_character] == '?')
	{
		int tries_count;
		for (tries_count = 0; tries_count < 10; tries_count++)
		{
			if (HAL_DictionariesDiffer(pBot->m_Profile.m_HAL->input_words, replywords))
				break;
			else
				replywords = BotHALBuildReplyDictionary(pBot, keywords);
		}

		if (tries_count < 10)
		{
			if (replywords->size == 0)
			{
				output[0] = 0;
				return;
			}

			for (i = 0; i < static_cast<int>(replywords->size); ++i)
				length += replywords->entry[i].length;

			char* temp = static_cast<char*>(std::realloc(output_template, sizeof(char) * length));
			if (temp == nullptr)
			{
				BotMessage(nullptr, 1, "HAL: HAL_MakeOutput() unable to reallocate output\n");
				std::free(output_template);
				return;
			}

			output_template = temp;

			length = 0;
			for (i = 0; i < static_cast<int>(replywords->size); ++i)
				for (j = 0; j < replywords->entry[i].length; ++j)
					output_template[length++] = replywords->entry[i].word[j];

			if (length > BOT_CHAT_MESSAGE_LENGTH)
				output_template[BOT_CHAT_MESSAGE_LENGTH - 1] = 0;
			else
				output_template[length] = 0;

			std::strcpy(output, output_template);
			return;
		}
	}

	else if (HAL_DictionariesDiffer(pBot->m_Profile.m_HAL->input_words, replywords))
	{
		if (replywords->size == 0)
		{
			output[0] = 0;
			return;
		}

		for (i = 0; i < static_cast<int>(replywords->size); ++i)
			length += replywords->entry[i].length;

		char* temp = static_cast<char*>(std::realloc(output_template, sizeof(char) * length));
		
		if (temp == nullptr)
		{
			BotMessage(nullptr, 1, "HAL: HAL_MakeOutput() unable to reallocate output\n");
			std::free(output_template);
			return;
		}
		output_template = temp;

		length = 0;

		for (i = 0; i < static_cast<int>(replywords->size); ++i)
			for (j = 0; j < replywords->entry[i].length; ++j)
				output_template[length++] = replywords->entry[i].word[j];

		if (length > BOT_CHAT_MESSAGE_LENGTH - 1)
			output_template[BOT_CHAT_MESSAGE_LENGTH - 1] = 0;
		else
			output_template[length] = 0;

		std::strcpy(output, output_template);
		return;
	}
}

unsigned short HAL_AddWord(HAL_DICTIONARY* dictionary, const HAL_STRING word)
{

	int i;
	bool found;

	if (dictionary == nullptr)
		return 0;

	const int position = HAL_SearchDictionary(dictionary, word, &found);
	if (found && dictionary->index != nullptr)
		return dictionary->index[position];

	dictionary->size++;

	if (dictionary->index == nullptr)
	{
		dictionary->index = static_cast<unsigned short*>(std::malloc(sizeof(unsigned short) * dictionary->size));
		if (dictionary->index == nullptr)
		{
			BotMessage(nullptr, 1, "HAL: HAL_AddWord() unable to allocate the dictionary index\n");
			dictionary->size--;
			return 0;
		}
	}
	else
	{
		unsigned short* temp = static_cast<unsigned short*>(std::realloc(dictionary->index,
			sizeof(unsigned short) * dictionary->size));
		if (temp == nullptr)
		{
			BotMessage(nullptr, 1, "HAL: HAL_AddWord() unable to reallocate the dictionary index\n");
			dictionary->size--;
			return 0;
		}
		dictionary->index = temp;
	}

	if (dictionary->entry == nullptr)
	{
		dictionary->entry = static_cast<HAL_STRING*>(std::malloc(sizeof(HAL_STRING) * dictionary->size));
		if (dictionary->entry == nullptr)
		{
			BotMessage(nullptr, 1, "HAL: HAL_AddWord() unable to allocate the dictionary to %d elements\n", dictionary->size);
			dictionary->size--;
			return 0;
		}
	}
	else
	{
		HAL_STRING* tempEntry = static_cast<HAL_STRING*>(std::realloc(dictionary->entry,
			sizeof(HAL_STRING) * dictionary->size));
		if (tempEntry == nullptr)
		{
			BotMessage(nullptr, 1, "HAL: HAL_AddWord() unable to reallocate the dictionary to %d elements\n", dictionary->size);
			dictionary->size--;
			return 0;
		}
		dictionary->entry = tempEntry;
	}

	dictionary->entry[dictionary->size - 1].length = word.length;
	dictionary->entry[dictionary->size - 1].word = static_cast<char*>(std::malloc(sizeof(char) * (word.length + 1)));
	if (dictionary->entry[dictionary->size - 1].word == nullptr)
	{
		BotMessage(nullptr, 1, "HAL: HAL_AddWord() unable to allocate the word\n");
		dictionary->entry[dictionary->size - 1].length = 0;
		dictionary->size--;
		return 0;
	}

	for (i = 0; i < word.length; ++i)
		dictionary->entry[dictionary->size - 1].word[i] = word.word[i];
	dictionary->entry[dictionary->size - 1].word[word.length] = 0;

	for (i = dictionary->size - 1; i > position; --i)
		dictionary->index[i] = dictionary->index[i - 1];

	dictionary->index[position] = static_cast<unsigned short>(dictionary->size) - 1;

	return dictionary->index[position];
}

int HAL_SearchDictionary(const HAL_DICTIONARY* dictionary, const HAL_STRING word, bool* find)
{

	if (dictionary == nullptr)
	{
		*find = false;
		return 0;
	}

	if (dictionary->size == 0)
	{
		*find = false;
		return 0;
	}

	int imin = 0;
	int imax = dictionary->size - 1;


	while (true)
	{
		const int middle = (imin + imax) / 2;
		const int compar = HAL_CompareWords(word, dictionary->entry[dictionary->index[middle]]);

		if (compar == 0)
		{
			*find = true;
			return middle;
		}
		else if (compar > 0)
		{
			if (imax == middle)
			{
				*find = false;
				return middle + 1;
			}

			imin = middle + 1;
		}
		else
		{
			if (imin == middle)
			{
				*find = false;
				return middle;
			}

			imax = middle - 1;
		}
	}
}

unsigned short HAL_FindWord(const HAL_DICTIONARY* dictionary, const HAL_STRING word)
{

	bool found;
	const int position = HAL_SearchDictionary(dictionary, word, &found);

	if (found == 1)
		return dictionary->index[position];
	else
		return 0;
}

int HAL_CompareWords(const HAL_STRING word1, const HAL_STRING word2)
{

	try
	{
		const int bound = static_cast<int>(std::fmin(word1.length, word2.length));

		for (int i = 0; i < bound; ++i)
			if (toupper(word1.word[i]) != toupper(word2.word[i]))
				return toupper(word1.word[i]) - toupper(word2.word[i]);
	}
	catch (...)
	{
		BotMessage(nullptr, 2, "First chance exception in HAL_CompareWords()\r\n(May be a problem with HAL Files)");
	}
	if (word1.length < word2.length)
		return -1;
	else if (word1.length > word2.length)
		return 1;
	else
		return 0;
}

void HAL_InitializeDictionary(HAL_DICTIONARY* dictionary)
{

	if (dictionary == nullptr)
		return;

	constexpr HAL_STRING word = { 7, "<ERROR>" };
	constexpr HAL_STRING end = { 5, "<FIN>" };

	(void)HAL_AddWord(dictionary, word);
	(void)HAL_AddWord(dictionary, end);
}

HAL_DICTIONARY* HAL_NewDictionary()
{

	HAL_DICTIONARY* dictionary = static_cast<HAL_DICTIONARY*>(std::malloc(sizeof(HAL_DICTIONARY)));
	if (dictionary == nullptr)
	{
		BotMessage(nullptr, 1, "HAL: HAL_NewDictionary() unable to allocate dictionary\n");
		return nullptr;
	}

	dictionary->size = 0;
	dictionary->index = nullptr;
	dictionary->entry = nullptr;

	return dictionary;
}

void HAL_SaveDictionary(std::FILE* file, const HAL_DICTIONARY* dictionary)
{

	if (file == nullptr || dictionary == nullptr)
		return;

	std::fwrite(&dictionary->size, sizeof(unsigned long), 1, file);

	for (int i = 0; i < static_cast<int>(dictionary->size); ++i)
	{
		std::fwrite(&dictionary->entry[i].length, sizeof(unsigned char), 1, file);
		for (int j = 0; j < dictionary->entry[i].length; ++j)
			std::fwrite(&dictionary->entry[i].word[j], sizeof(char), 1, file);
	}
}

void HAL_LoadDictionary(std::FILE* file, HAL_DICTIONARY* dictionary)
{

	int size;
	HAL_STRING word;

	if (file == nullptr)
		return;

	std::fread(&size, sizeof(unsigned long), 1, file);

	for (int i = 0; i < size; ++i)
	{
		std::fread(&word.length, sizeof(unsigned char), 1, file);

		word.word = static_cast<char*>(std::malloc(sizeof(char) * (word.length + 1)));

		if (word.word == nullptr)
		{
			BotMessage(nullptr, 1, "HAL: HAL_LoadDictionary() unable to allocate word\n");
			continue;
		}

		std::fread(word.word, sizeof(char), word.length, file);

		word.word[word.length] = 0;

		HAL_AddWord(dictionary, word);

		std::free(word.word);

		word.word = nullptr;
	}
}

HAL_TREE* HAL_NewNode()
{

	HAL_TREE* node = static_cast<HAL_TREE*>(std::malloc(sizeof(HAL_TREE)));
	if (node == nullptr)
	{
		BotMessage(nullptr, 1, "HAL: HAL_NewNode() unable to allocate node\n");
		return nullptr;
	}

	node->symbol = 0;
	node->usage = 0;
	node->count = 0;
	node->branch = 0;
	node->tree = nullptr;

	return node;
}

HAL_MODEL* HAL_NewModel(const int order)
{

	HAL_MODEL* model = static_cast<HAL_MODEL*>(std::malloc(sizeof(HAL_MODEL)));
	if (model == nullptr)
	{
		BotMessage(nullptr, 1, "HAL: HAL_NewModel() unable to allocate model\n");
		return nullptr;
	}

	model->order = static_cast<unsigned char>(order);
	model->forward = HAL_NewNode();
	model->backward = HAL_NewNode();
	model->context = static_cast<HAL_TREE**>(std::malloc(sizeof(HAL_TREE*) * (order + 2)));
	if (model->context == nullptr)
		BotMessage(nullptr, 1, "HAL: HAL_NewModel() unable to allocate context array\n");

	if (model->forward == nullptr || model->backward == nullptr || model->context == nullptr)
	{
		std::free(model->forward);
		std::free(model->backward);
		std::free(model->context);
		std::free(model);
		return nullptr;
	}

	HAL_InitializeContext(model);
	model->dictionary = HAL_NewDictionary();
	HAL_InitializeDictionary(model->dictionary);

	return model;
}

void HAL_UpdateModel(const HAL_MODEL* model, const int symbol)
{

	for (int i = model->order + 1; i > 0; --i)
		if (model->context[i - 1] != nullptr)
			model->context[i] = HAL_AddSymbol(model->context[i - 1], static_cast<unsigned short>(symbol));

	return;
}

void HAL_UpdateContext(const HAL_MODEL* model, const int symbol)
{

	for (int i = model->order + 1; i > 0; --i)
		if (model->context[i - 1] != nullptr)
			model->context[i] = HAL_FindSymbol(model->context[i - 1], symbol);
}

HAL_TREE* HAL_AddSymbol(HAL_TREE* tree, const unsigned short symbol)
{

	HAL_TREE* node = HAL_FindSymbolAdd(tree, symbol);

	if (node == nullptr)
		return nullptr;

	if (node->count < 65535)
	{
		node->count++;
		tree->usage++;
	}

	return node;
}

HAL_TREE* HAL_FindSymbol(HAL_TREE* node, const int symbol)
{

	HAL_TREE* found = nullptr;
	bool found_symbol = false;

	const int i = HAL_SearchNode(node, symbol, &found_symbol);
	if (found_symbol)
		found = node->tree[i];

	return found;
}

HAL_TREE* HAL_FindSymbolAdd(HAL_TREE* node, const int symbol)
{

	HAL_TREE* found;
	bool found_symbol = false;

	const int i = HAL_SearchNode(node, symbol, &found_symbol);

	if (found_symbol)
		found = node->tree[i];
	else
	{
		found = HAL_NewNode();

		if (found == nullptr)
			return nullptr;

		found->symbol = static_cast<unsigned short>(symbol);
		HAL_AddNode(node, found, i);
	}

	return found;
}

void HAL_AddNode(HAL_TREE* tree, HAL_TREE* node, const int position)
{

	if (tree->tree == nullptr)
		tree->tree = static_cast<HAL_TREE**>(std::malloc(sizeof(HAL_TREE*) * (tree->branch + 1)));
	else
	{
		HAL_TREE** temp = static_cast<HAL_TREE**>(std::realloc(tree->tree, sizeof(HAL_TREE*) * (tree->branch + 1)));
		if (temp == nullptr)
		{
			BotMessage(nullptr, 1, "HAL: HAL_AddNode() unable to reallocate subtree\n");
			return;
		}
		tree->tree = temp;
	}

	if (tree->tree == nullptr)
	{
		BotMessage(nullptr, 1, "HAL: HAL_AddNode() unable to allocate subtree\n");
		return;
	}

	for (int i = tree->branch; i > position; --i)
		tree->tree[i] = tree->tree[i - 1];

	tree->tree[position] = node;
	tree->branch++;
}

int HAL_SearchNode(const HAL_TREE* node, const int symbol, bool* found_symbol)
{

	if (node->branch == 0)
	{
		*found_symbol = false;
		return 0;
	}

	int imin = 0;
	int imax = node->branch - 1;

	while (true)
	{
		const int middle = (imin + imax) / 2;
		const int compar = symbol - node->tree[middle]->symbol;

		if (compar == 0)
		{
			*found_symbol = true;
			return middle;
		}
		else if (compar > 0)
		{
			if (imax == middle)
			{
				*found_symbol = false;
				return middle + 1;
			}

			imin = middle + 1;
		}
		else
		{
			if (imin == middle)
			{
				*found_symbol = false;
				return middle;
			}

			imax = middle - 1;
		}
	}
}

void HAL_InitializeContext(const HAL_MODEL* model)
{

	for (int i = 0; i <= model->order; ++i)
		model->context[i] = nullptr;
}

void HAL_Learn(const HAL_MODEL* model, const HAL_DICTIONARY* words)
{

	int i;
	unsigned short symbol;

	if (model == nullptr || words == nullptr)
		return;

	if (words->size <= model->order)
		return;

	HAL_InitializeContext(model);
	model->context[0] = model->forward;

	for (i = 0; i < static_cast<int>(words->size); ++i)
	{
		symbol = HAL_AddWord(model->dictionary, words->entry[i]);
		HAL_UpdateModel(model, symbol);
	}

	HAL_UpdateModel(model, 1);

	HAL_InitializeContext(model);
	model->context[0] = model->backward;

	for (i = words->size - 1; i >= 0; --i)
	{
		symbol = HAL_FindWord(model->dictionary, words->entry[i]);
		HAL_UpdateModel(model, symbol);
	}

	HAL_UpdateModel(model, 1);

	return;
}

void HAL_SaveTree(std::FILE* file, const HAL_TREE* node)
{

	if (node)
	{
		std::fwrite(&node->symbol, sizeof(unsigned short), 1, file);
		std::fwrite(&node->usage, sizeof(unsigned long), 1, file);
		std::fwrite(&node->count, sizeof(unsigned short), 1, file);
		std::fwrite(&node->branch, sizeof(unsigned short), 1, file);

		for (int i = 0; i < node->branch; ++i)
			HAL_SaveTree(file, node->tree[i]);
	}
}

void HAL_LoadTree(std::FILE* file, HAL_TREE* node)
{

	std::fread(&node->symbol, sizeof(unsigned short), 1, file);
	std::fread(&node->usage, sizeof(unsigned long), 1, file);
	std::fread(&node->count, sizeof(unsigned short), 1, file);
	std::fread(&node->branch, sizeof(unsigned short), 1, file);

	if (node->branch == 0)
		return;

	node->tree = static_cast<HAL_TREE**>(std::malloc(sizeof(HAL_TREE*) * node->branch));
	if (node->tree == nullptr)
	{
		BotMessage(nullptr, 1, "HAL: HAL_LoadTree() unable to allocate subtree\n");
		node->branch = 0;
		return;
	}

	for (int i = 0; i < node->branch; ++i)
	{
		node->tree[i] = HAL_NewNode();

		if (node->tree[i] == nullptr)
		{
			node->branch = static_cast<unsigned short>(i);
			return;
		}

		HAL_LoadTree(file, node->tree[i]);
	}
}

void HAL_MakeWords(char* input, HAL_DICTIONARY* words)
{
	int offset = 0;

	if (!input || !*input || words == nullptr)
		return;


	size_t iLen = std::strlen(input);

	HAL_EmptyDictionary(words);

	while (true)
	{
		if (HAL_BoundaryExists(input, offset))
		{
			if (words->entry == nullptr)
				words->entry = static_cast<HAL_STRING*>(std::malloc((words->size + 1) * sizeof(HAL_STRING)));
			else
			{
				HAL_STRING* temp = static_cast<HAL_STRING*>(std::realloc(words->entry, (words->size + 1) * sizeof(HAL_STRING)));
				if (temp == nullptr)
				{
					BotMessage(nullptr, 1, "HAL_MakeWords() unable to reallocate dictionary\n");
					return;
				}
				words->entry = temp;
			}

			if (words->entry == nullptr)
			{
				BotMessage(nullptr, 1, "HAL_MakeWords() unable to allocate dictionary\n");
				return;
			}

			words->entry[words->size].length = static_cast<unsigned char>(offset);
			words->entry[words->size].word = input;
			words->size++;

			if (offset == static_cast<int>(std::strlen(input)))
				break;

			input += offset;
			offset = 0;
		}
		else
			offset++;
	}
	return;
}


































































bool HAL_BoundaryExists(const char* string, const int position)
{

	if (position == 0)
		return false;

	if (position == static_cast<int>(std::strlen(string)))
		return true;

	if (string[position] == '\'' && isalpha(string[position - 1]) != 0
		&& isalpha(string[position + 1]) != 0)
		return false;

	if (position > 1 && string[position - 1] == '\''
		&& isalpha(string[position - 2]) != 0 && isalpha(string[position]) != 0)
		return false;

	if (isalpha(string[position]) != 0 && isalpha(string[position - 1]) == 0)
		return true;

	if (isalpha(string[position]) == 0 && isalpha(string[position - 1]) != 0)
		return true;

	if (isdigit(string[position]) != isdigit(string[position - 1]))
		return true;

	return false;
}

bool HAL_DictionariesDiffer(const HAL_DICTIONARY* words1, const HAL_DICTIONARY* words2)
{

	if (words1->size != words2->size)
		return true;

	for (int i = 0; i < static_cast<int>(words1->size); ++i)
		if (HAL_CompareWords(words1->entry[i], words2->entry[i]) != 0)
			return true;

	return false;
}

HAL_DICTIONARY* BotHALMakeKeywords(CBot* pBot, const HAL_DICTIONARY* words)
{

	static HAL_DICTIONARY* keys = nullptr;
	int i;
	int j;
	int c;

	if (!pBot)
		return nullptr;
	if (!pBot->IsUsed() || pBot->m_Profile.m_HAL == nullptr || words == nullptr)
		return nullptr;

	if (keys == nullptr)
		keys = HAL_NewDictionary();

	if (keys == nullptr)
		return nullptr;

	for (i = 0; i < static_cast<int>(keys->size); ++i)
	{
		std::free(keys->entry[i].word);

		keys->entry[i].word = nullptr;
	}

	HAL_EmptyDictionary(keys);

	for (i = 0; i < static_cast<int>(words->size); ++i)
	{

		c = 0;

		if (pBot->m_Profile.m_HAL->swappable_keywords != nullptr)
			for (j = 0; j < pBot->m_Profile.m_HAL->swappable_keywords->size; ++j)
				if (HAL_CompareWords(pBot->m_Profile.m_HAL->swappable_keywords->from[j], words->entry[i]) == 0)
				{
					BotHALAddKeyword(pBot, keys, pBot->m_Profile.m_HAL->swappable_keywords->to[j]);
					++c;
				}

		if (c == 0)
			BotHALAddKeyword(pBot, keys, words->entry[i]);
	}

	if (keys->size > 0)
		for (i = 0; i < static_cast<int>(words->size); ++i)
		{
			c = 0;

			if (pBot->m_Profile.m_HAL->swappable_keywords != nullptr)
				for (j = 0; j < pBot->m_Profile.m_HAL->swappable_keywords->size; ++j)
					if (HAL_CompareWords(pBot->m_Profile.m_HAL->swappable_keywords->from[j], words->entry[i]) == 0)
					{
						BotHALAddAuxiliaryKeyword(pBot, keys, pBot->m_Profile.m_HAL->swappable_keywords->to[j]);
						++c;
					}

			if (c == 0)
				BotHALAddAuxiliaryKeyword(pBot, keys, words->entry[i]);
		}

	return keys;
}

int strpos(char* pos, char* start)
{
	return int(pos) - int(start);
}

void FillStringArea(char* string, const int maxstring, char* fill, int maxfill, const int start, const int end)
{
	const int size = sizeof(char) * (maxstring + 1);

	char* before = static_cast<char*>(std::malloc(size));
	char* after = static_cast<char*>(std::malloc(size));

	if (before == nullptr || after == nullptr)
	{
		BotMessage(nullptr, 1, "FillStringArea() unable to allocate memory\n");
		std::free(before);
		std::free(after);
		return;
	}

	std::memset(before, 0, size);
	std::memset(after, 0, size);

	std::strncpy(before, string, start);
	std::strncpy(after, &string[end], maxstring - end);

	snprintf(string, maxstring, "%s%s%s", before, fill, after);

	std::free(before);

	std::free(after);
}

void BotHALAddKeyword(const CBot* pBot, HAL_DICTIONARY* keys, const HAL_STRING word)
{

	if (!pBot || !pBot->IsUsed())
		return;

	int symbol = HAL_FindWord(pBot->m_Profile.m_HAL->bot_model->dictionary, word);

	if (symbol == 0)
		return;

	if (isalnum(word.word[0]) == 0)
		return;

	symbol = HAL_FindWord(pBot->m_Profile.m_HAL->banned_keywords, word);

	if (symbol != 0)
		return;




















































































	symbol = HAL_FindWord(pBot->m_Profile.m_HAL->auxiliary_keywords, word);

	if (symbol != 0)
		return;

	HAL_AddWord(keys, word);
}

void BotHALAddAuxiliaryKeyword(const CBot* pBot, HAL_DICTIONARY* keys, const HAL_STRING word)
{

	if (!pBot || !pBot->IsUsed())
		return;

	int symbol = HAL_FindWord(pBot->m_Profile.m_HAL->bot_model->dictionary, word);

	if (symbol == 0)
		return;

	if (isalnum(word.word[0]) == 0)
		return;

	symbol = HAL_FindWord(pBot->m_Profile.m_HAL->auxiliary_keywords, word);
	if (symbol == 0)
		return;

	HAL_AddWord(keys, word);
}

HAL_DICTIONARY* BotHALBuildReplyDictionary(CBot* pBot, HAL_DICTIONARY* keys)
{

	static HAL_DICTIONARY* replies = nullptr;
	int i;
	int symbol;
	bool start = true;

	if (!pBot || !pBot->IsUsed())
		return nullptr;

	if (replies == nullptr)
		replies = HAL_NewDictionary();

	if (replies == nullptr)
		return nullptr;

	HAL_EmptyDictionary(replies);

	HAL_InitializeContext(pBot->m_Profile.m_HAL->bot_model);
	pBot->m_Profile.m_HAL->bot_model->context[0] = pBot->m_Profile.m_HAL->bot_model->forward;
	pBot->m_Profile.m_HAL->keyword_is_used = false;

	while (true)
	{
		if (start == 1)
			symbol = BotHALSeedReply(pBot, keys);
		else
			symbol = BotHALBabble(pBot, keys, replies);

		if (symbol == 0 || symbol == 1)
			break;

		start = false;

		if (replies->entry == nullptr)
			replies->entry = static_cast<HAL_STRING*>(std::malloc((replies->size + 1) * sizeof(HAL_STRING)));
		else
		{
			HAL_STRING* temp = static_cast<HAL_STRING*>(std::realloc(replies->entry, (replies->size + 1) * sizeof(HAL_STRING)));
			if (temp == nullptr)
			{
				BotMessage(nullptr, 1, "HAL: BotHALBuildReplyDictionary() unable to reallocate dictionary\n");
				return replies;
			}
			replies->entry = temp;
		}

		if (replies->entry == nullptr)
		{
			BotMessage(nullptr, 1, "HAL: BotHALBuildReplyDictionary() unable to allocate dictionary\n");
			return replies;
		}

		replies->entry[replies->size].length = pBot->m_Profile.m_HAL->bot_model->dictionary->entry[symbol].length;
		replies->entry[replies->size].word = pBot->m_Profile.m_HAL->bot_model->dictionary->entry[symbol].word;
		replies->size++;

		HAL_UpdateContext(pBot->m_Profile.m_HAL->bot_model, symbol);
	}

	HAL_InitializeContext(pBot->m_Profile.m_HAL->bot_model);
	pBot->m_Profile.m_HAL->bot_model->context[0] = pBot->m_Profile.m_HAL->bot_model->backward;

	if (replies->size > 0)
		for (i = static_cast<int>(std::fmin(replies->size - 1, pBot->m_Profile.m_HAL->bot_model->order)); i >= 0; --i)
		{
			symbol = HAL_FindWord(pBot->m_Profile.m_HAL->bot_model->dictionary, replies->entry[i]);
			HAL_UpdateContext(pBot->m_Profile.m_HAL->bot_model, symbol);
		}

	while (true)
	{
		symbol = BotHALBabble(pBot, keys, replies);
		if (symbol == 0 || symbol == 1)
			break;

		if (replies->entry == nullptr)
			replies->entry = static_cast<HAL_STRING*>(std::malloc((replies->size + 1) * sizeof(HAL_STRING)));
		else
		{
			HAL_STRING* temp = static_cast<HAL_STRING*>(std::realloc(replies->entry, (replies->size + 1) * sizeof(HAL_STRING)));
			if (temp == nullptr)
			{
				BotMessage(nullptr, 1, "HAL: BotHALBuildReplyDictionary() unable to reallocate dictionary\n");
				return replies;
			}
			replies->entry = temp;
		}

		if (replies->entry == nullptr)
		{
			BotMessage(nullptr, 1, "HAL: BotHALBuildReplyDictionary() unable to allocate dictionary\n");
			return replies;
		}

		for (i = replies->size; i > 0; --i)
		{
			replies->entry[i].length = replies->entry[i - 1].length;
			replies->entry[i].word = replies->entry[i - 1].word;
		}

		replies->entry[0].length = pBot->m_Profile.m_HAL->bot_model->dictionary->entry[symbol].length;
		replies->entry[0].word = pBot->m_Profile.m_HAL->bot_model->dictionary->entry[symbol].word;
		replies->size++;

		HAL_UpdateContext(pBot->m_Profile.m_HAL->bot_model, symbol);
	}

	return replies;
}

int BotHALBabble(const CBot* pBot, const HAL_DICTIONARY* keys, HAL_DICTIONARY* words)
{

	const HAL_TREE* node = nullptr;
	int i;
	int symbol = 0;

	if (!pBot || !pBot->IsUsed())
		return 0;

	for (i = 0; i <= pBot->m_Profile.m_HAL->bot_model->order; ++i)
		if (pBot->m_Profile.m_HAL->bot_model->context[i] != nullptr)
			node = pBot->m_Profile.m_HAL->bot_model->context[i];

	if (node->branch == 0)
		return 0;

	i = RANDOM_LONG(0, node->branch - 1);
	int count = RANDOM_LONG(0, node->usage - 1);

	while (count >= 0)
	{
		symbol = node->tree[i]->symbol;

		if (HAL_FindWord(keys, pBot->m_Profile.m_HAL->bot_model->dictionary->entry[symbol]) != 0
			&& (pBot->m_Profile.m_HAL->keyword_is_used || HAL_FindWord(pBot->m_Profile.m_HAL->auxiliary_keywords, pBot->m_Profile.m_HAL->bot_model->dictionary->entry[symbol]) == 0)
			&& !HAL_WordExists(words, pBot->m_Profile.m_HAL->bot_model->dictionary->entry[symbol]))
		{
			pBot->m_Profile.m_HAL->keyword_is_used = true;
			break;
		}

		count -= node->tree[i]->count;

		i = i >= node->branch - 1 ? 0 : i + 1;
	}

	return symbol;
}

bool HAL_WordExists(const HAL_DICTIONARY* dictionary, const HAL_STRING word)
{

	for (int i = 0; i < static_cast<int>(dictionary->size); ++i)
		if (HAL_CompareWords(dictionary->entry[i], word) == 0)
			return true;

	return false;
}

int BotHALSeedReply(const CBot* pBot, const HAL_DICTIONARY* keys)
{

	int symbol;

	if (pBot->m_Profile.m_HAL->bot_model->context[0]->branch == 0)
		symbol = 0;
	else
		symbol = pBot->m_Profile.m_HAL->bot_model->context[0]->tree[RANDOM_LONG(0, pBot->m_Profile.m_HAL->bot_model->context[0]->branch - 1)]->symbol;

	if (keys->size > 0)
	{
		int i = RANDOM_LONG(0, keys->size - 1);
		const int stop = i;

		while (true)
		{
			if (HAL_FindWord(pBot->m_Profile.m_HAL->bot_model->dictionary, keys->entry[i]) != 0 && HAL_FindWord(pBot->m_Profile.m_HAL->auxiliary_keywords, keys->entry[i]) == 0)
			{
				symbol = HAL_FindWord(pBot->m_Profile.m_HAL->bot_model->dictionary, keys->entry[i]);
				return symbol;
			}

			i++;

			if (i == static_cast<int>(keys->size))
				i = 0;

			if (i == stop)
				return symbol;
		}
	}

	return symbol;
}

HAL_SWAP* HAL_NewSwap()
{

	HAL_SWAP* list = static_cast<HAL_SWAP*>(std::malloc(sizeof(HAL_SWAP)));
	if (list == nullptr)
	{
		BotMessage(nullptr, 1, "HAL: HAL_NewSwap() unable to allocate swap\n");
		return nullptr;
	}

	list->size = 0;
	list->from = nullptr;
	list->to = nullptr;

	return list;
}

void HAL_AddSwap(HAL_SWAP* list, const char* s, const char* d)
{

	if (list == nullptr)
		return;

	if (list->from == nullptr)
	{
		list->from = static_cast<HAL_STRING*>(std::malloc(sizeof(HAL_STRING)));
		if (list->from == nullptr)
			BotMessage(nullptr, 1, "HAL: HAL_AddSwap() unable to allocate list->from\n");
	}

	if (list->to == nullptr)
	{
		list->to = static_cast<HAL_STRING*>(std::malloc(sizeof(HAL_STRING)));
		if (list->to == nullptr)
			BotMessage(nullptr, 1, "HAL: HAL_AddSwap() unable to allocate list->to\n");
	}

	HAL_STRING* tempFrom = static_cast<HAL_STRING*>(std::realloc(list->from, sizeof(HAL_STRING) * (list->size + 1)));
	if (tempFrom == nullptr)
	{
		BotMessage(nullptr, 1, "HAL: HAL_AddSwap() unable to reallocate from\n");
		return;
	}
	list->from = tempFrom;

	HAL_STRING* tempTo = static_cast<HAL_STRING*>(std::realloc(list->to, sizeof(HAL_STRING) * (list->size + 1)));
	if (tempTo == nullptr)
	{
		BotMessage(nullptr, 1, "HAL: HAL_AddSwap() unable to reallocate to\n");
		return;
	}
	list->to = tempTo;

	const size_t sLen = std::strlen(s);
	const size_t dLen = std::strlen(d);

	list->from[list->size].length = static_cast<unsigned char>(sLen > 255 ? 255 : sLen);
	list->from[list->size].word = strdup(s);
	list->to[list->size].length = static_cast<unsigned char>(dLen > 255 ? 255 : dLen);
	list->to[list->size].word = strdup(d);
	list->size++;
}

HAL_SWAP* HAL_InitializeSwap(const char* filename)
{

	HAL_SWAP* list = HAL_NewSwap();

	if (filename == nullptr)
		return list;

	std::FILE* fp = std::fopen(filename, "r");
	if (fp == nullptr)
		return list;

	while (!std::feof(fp))
	{
		char buffer[1024];

		if (std::fgets(buffer, 1024, fp) == nullptr)
			break;

		if (buffer[0] == '#' || buffer[0] == '\n')
			continue;

		const char* from = std::strtok(buffer, "\t");
		const char* to = std::strtok(nullptr, "\t\n#");

		HAL_AddSwap(list, from, to);
	}

	std::fclose(fp);
	return list;
}

HAL_DICTIONARY* HAL_InitializeList(const char* filename)
{

	HAL_DICTIONARY* list = HAL_NewDictionary();

	if (filename == nullptr)
		return list;

	std::FILE* fp = std::fopen(filename, "r");
	if (fp == nullptr)
		return list;

	while (!std::feof(fp))
	{
		char buffer[1024];

		if (std::fgets(buffer, 1024, fp) == nullptr)
			break;

		if (buffer[0] == '#' || buffer[0] == '\n')
			continue;

		const char* string = std::strtok(buffer, "\t\n#");

		if (string != nullptr && string[0] != '\0')
		{
			HAL_STRING word;

			const size_t strLen = std::strlen(string);
			word.length = static_cast<unsigned char>(strLen > 255 ? 255 : strLen);
			word.word = strdup(buffer);
			HAL_AddWord(list, word);
		}
	}

	std::fclose(fp);
	return list;
}

void HAL_EmptyDictionary(HAL_DICTIONARY* dictionary)
{

	if (dictionary == nullptr)
		return;

	if (dictionary->entry != nullptr)
	{
		try
		{
			std::free(dictionary->entry);
		}

		catch (...)
		{
			BotMessage(nullptr, 0, "exception freeing MegaHAL dictionary entry (Argh!!) Not freeing\n");
		}

		dictionary->entry = nullptr;
	}

	if (dictionary->index != nullptr)
	{
		try
		{
			std::free(dictionary->index);
		}

		catch (...)
		{
			BotMessage(nullptr, 0, "exception freeing MegaHAL dictionary index (Argh!!) Not freeing\n");
		}

		dictionary->index = nullptr;
	}

	dictionary->size = 0;
}

void HAL_FreeModel(HAL_MODEL* model)
{

	if (model == nullptr)
		return;

	HAL_FreeTree(model->forward);

	model->forward = nullptr;

	HAL_FreeTree(model->backward);

	model->backward = nullptr;

	std::free(model->context);

	model->context = nullptr;

	if (model->dictionary != nullptr)
	{
		HAL_EmptyDictionary(model->dictionary);
		std::free(model->dictionary);
	}

	model->dictionary = nullptr;

	std::free(model);
}

void HAL_FreeTree(HAL_TREE* tree)
{

	if (tree == nullptr)
		return;

	if (tree->tree != nullptr)
	{
		for (int i = 0; i < tree->branch; ++i)
			HAL_FreeTree(tree->tree[i]);

		std::free(tree->tree);
		tree->tree = nullptr;
	}

	std::free(tree);
}

void HAL_FreeSwap(HAL_SWAP* swap)
{

	if (swap == nullptr)
		return;

	for (int i = 0; i < swap->size; ++i)
	{
		std::free(swap->from[i].word);

		swap->from[i].word = nullptr;


		std::free(swap->to[i].word);

		swap->to[i].word = nullptr;
	}

	std::free(swap->from);

	swap->from = nullptr;

	std::free(swap->to);

	swap->to = nullptr;

	std::free(swap);
}

bool PrepareHALBrainForPersonality(bot_profile_t* pBotProfile)
{

	char ban_filename[256];
	char aux_filename[256];
	char swp_filename[256];
	char brn_filename[256];

	pBotProfile->m_HAL = static_cast<HAL_bot_t*>(std::malloc(sizeof(HAL_bot_t)));

	if (pBotProfile->m_HAL == nullptr)
		return false;

	pBotProfile->m_HAL->auxiliary_keywords = nullptr;
	pBotProfile->m_HAL->banned_keywords = nullptr;
	pBotProfile->m_HAL->bot_model = nullptr;
	pBotProfile->m_HAL->input_words = nullptr;
	pBotProfile->m_HAL->swappable_keywords = nullptr;
	pBotProfile->m_HAL->keyword_is_used = false;

	pBotProfile->m_HAL->bot_model = HAL_NewModel(BOT_HAL_MODEL_ORDER);

	if (pBotProfile->m_HAL->bot_model == nullptr)
	{
		std::free(pBotProfile->m_HAL);
		pBotProfile->m_HAL = nullptr;
		return false;
	}


	UTIL_BuildFileName(ban_filename, BOT_PROFILES_FOLDER, nullptr);
	UTIL_BuildFileName(aux_filename, BOT_PROFILES_FOLDER, nullptr);
	UTIL_BuildFileName(swp_filename, BOT_PROFILES_FOLDER, nullptr);


	char brn_file[256];

	snprintf(brn_file, sizeof(brn_file), "%d_hal.brn", pBotProfile->m_iProfileId);
	UTIL_BuildFileName(brn_filename, BOT_PROFILES_FOLDER, brn_file);


	if (pBotProfile->m_szHAL_BanFile)
		std::strcat(ban_filename, pBotProfile->m_szHAL_BanFile);
	else
	{
		char szFilename[16];

		snprintf(szFilename, sizeof(szFilename), "%d_hal.ban", pBotProfile->m_iProfileId);
		std::strcat(ban_filename, szFilename);
	}

	if (pBotProfile->m_szHAL_AuxFile)
		std::strcat(aux_filename, pBotProfile->m_szHAL_AuxFile);
	else
	{
		char szFilename[16];

		snprintf(szFilename, sizeof(szFilename), "%d_hal.aux", pBotProfile->m_iProfileId);
		std::strcat(aux_filename, szFilename);
	}

	if (pBotProfile->m_szHAL_SwapFile)
		std::strcat(swp_filename, pBotProfile->m_szHAL_SwapFile);
	else
	{
		char szFilename[16];

		snprintf(szFilename, sizeof(szFilename), "%d_hal.swp", pBotProfile->m_iProfileId);
		std::strcat(swp_filename, szFilename);
	}

	pBotProfile->m_HAL->banned_keywords = HAL_InitializeList(ban_filename);
	pBotProfile->m_HAL->auxiliary_keywords = HAL_InitializeList(aux_filename);
	pBotProfile->m_HAL->swappable_keywords = HAL_InitializeSwap(swp_filename);

	std::FILE* fp = std::fopen(brn_filename, "rb");
	if (fp != nullptr)
	{
		char cookie[32];

		std::fseek(fp, 0, SEEK_SET);
		std::fread(cookie, sizeof"RCBOTHAL", 1, fp);
		std::fclose(fp);

		if (std::strcmp(cookie, "RCBOTHAL") == 0)
			return false;
	}

	BotMessage(nullptr, 0, "bot profile (%d) HAL brain damaged!", pBotProfile->m_iProfileId);
	BotMessage(nullptr, 0, "inferring a new HAL brain to profile (%d)", pBotProfile->m_iProfileId);

	fp = std::fopen(brn_filename, "wb");

	if (fp == nullptr)
	{
		BotMessage(nullptr, 1, "PrepareHALBrainForPersonality(): writing permissions not allowed on profile (%d) HAL brain!", pBotProfile->m_iProfileId);
		return false;
	}

	std::fwrite("RCBOTHAL", sizeof"RCBOTHAL", 1, fp);
	std::fwrite(&pBotProfile->m_HAL->bot_model->order, sizeof(unsigned char), 1, fp);
	HAL_SaveTree(fp, pBotProfile->m_HAL->bot_model->forward);
	HAL_SaveTree(fp, pBotProfile->m_HAL->bot_model->backward);
	HAL_SaveDictionary(fp, pBotProfile->m_HAL->bot_model->dictionary);
	std::fclose(fp);

	return true;
}

bool LoadHALBrainForPersonality(const bot_profile_t* pBotProfile, const bool bPreTrain)
{

	char filename[512];
	char file[256];
	char cookie[sizeof"RCBOTHAL"];

	if (pBotProfile->m_HAL == nullptr || pBotProfile->m_HAL->bot_model == nullptr)
		return true;



	snprintf(file, sizeof(file), "%d_hal.brn", pBotProfile->m_iProfileId);

	UTIL_BuildFileName(filename, "botprofiles", file);

	std::FILE* fp = std::fopen(filename, "rb");
	if (fp == nullptr)
	{
		BotMessage(nullptr, 0, "LoadHALBrainForPersonality(): %s's HAL brain refuses to wake up! (file does not exist)", pBotProfile->m_szBotName);
		return true;
	}

	std::fread(cookie, sizeof"RCBOTHAL", 1, fp);

	if (std::strcmp(cookie, "RCBOTHAL") != 0)
	{
		BotMessage(nullptr, 0, "LoadHALBrainForPersonality(): %s's HAL brain damaged!", pBotProfile->m_szBotName);
		BotMessage(nullptr, 2, "damaged bot file, delete %s/%d.brn file", BOT_PROFILES_FOLDER, pBotProfile->m_iProfileId);
		std::fclose(fp);
		return true;
	}

	BotMessage(nullptr, 0, "HAL : restoring brain to %s\n", pBotProfile->m_szBotName);

	std::fread(&pBotProfile->m_HAL->bot_model->order, 1, 1, fp);
	HAL_LoadTree(fp, pBotProfile->m_HAL->bot_model->forward);
	HAL_LoadTree(fp, pBotProfile->m_HAL->bot_model->backward);
	HAL_LoadDictionary(fp, pBotProfile->m_HAL->bot_model->dictionary);
	std::fclose(fp);

	pBotProfile->m_HAL->input_words = HAL_NewDictionary();

	pBotProfile->m_HAL->keyword_is_used = false;


	if (bPreTrain)
	{
		char trn_filename[256];

		UTIL_BuildFileName(trn_filename, BOT_PROFILES_FOLDER);

		if (pBotProfile->m_szHAL_PreTrainFile)
		{
			std::strcat(trn_filename, "/");
			std::strcat(trn_filename, pBotProfile->m_szHAL_PreTrainFile);
		}
		else
		{
			char szFilename[16];

			snprintf(szFilename, sizeof(szFilename), "%d_hal.trn", pBotProfile->m_iProfileId);
			std::strcat(trn_filename, szFilename);
		}

		fp = std::fopen(trn_filename, "r");

		if (fp != nullptr)
		{
			char szBuffer[256];

			while (std::fgets(szBuffer, 255, fp) != nullptr)
			{
				szBuffer[255] = 0;

				if (szBuffer[0] == '#')
					continue;
				if (!szBuffer[0])
					continue;

				const size_t iLen = std::strlen(szBuffer);
				if (iLen > 0 && szBuffer[iLen - 1] == '\n')
					szBuffer[iLen - 1] = 0;

				HAL_MakeWords(szBuffer, pBotProfile->m_HAL->input_words);
				HAL_Learn(pBotProfile->m_HAL->bot_model, pBotProfile->m_HAL->input_words);
			}

			std::fclose(fp);
		}
	}

	return false;
}

void SaveHALBrainForPersonality(const bot_profile_t* pBotProfile)
{

	char file[256];
	char filename[256];

	if (pBotProfile->m_HAL == nullptr || pBotProfile->m_HAL->bot_model == nullptr)
		return;

	snprintf(file, sizeof(file), "%d_hal.brn", pBotProfile->m_iProfileId);

	UTIL_BuildFileName(filename, "botprofiles", file);

	std::FILE* fp = std::fopen(filename, "wb");
	if (fp == nullptr)
	{
		BotMessage(nullptr, 0, "Unable to save profile %d's HAL brain to %s\n", pBotProfile->m_iProfileId, filename);
		return;
	}

	std::fwrite("RCBOTHAL", sizeof"RCBOTHAL", 1, fp);
	std::fwrite(&pBotProfile->m_HAL->bot_model->order, sizeof(unsigned char), 1, fp);
	HAL_SaveTree(fp, pBotProfile->m_HAL->bot_model->forward);
	HAL_SaveTree(fp, pBotProfile->m_HAL->bot_model->backward);
	HAL_SaveDictionary(fp, pBotProfile->m_HAL->bot_model->dictionary);

	std::fclose(fp);
}

void FreeHALBrain(const bot_profile_t* pBotProfile)
{
	if (!pBotProfile->m_HAL || !pBotProfile->m_HAL->bot_model)
		return;
	if (pBotProfile->m_HAL->bot_model->dictionary)
	{
		for (int j = 0; j < static_cast<int>(pBotProfile->m_HAL->bot_model->dictionary->size); j++)
		{
			{
				std::free(pBotProfile->m_HAL->bot_model->dictionary->entry[j].word);
			}

			pBotProfile->m_HAL->bot_model->dictionary->entry[j].word = nullptr;
		}

		HAL_EmptyDictionary(pBotProfile->m_HAL->bot_model->dictionary);

		std::free(pBotProfile->m_HAL->bot_model->dictionary);

		pBotProfile->m_HAL->bot_model->dictionary = nullptr;
	}

	HAL_EmptyDictionary(pBotProfile->m_HAL->input_words);
	pBotProfile->m_HAL->input_words = nullptr;
	HAL_EmptyDictionary(pBotProfile->m_HAL->banned_keywords);
	pBotProfile->m_HAL->banned_keywords = nullptr;
	HAL_EmptyDictionary(pBotProfile->m_HAL->auxiliary_keywords);
	pBotProfile->m_HAL->auxiliary_keywords = nullptr;

	HAL_FreeModel(pBotProfile->m_HAL->bot_model);
	pBotProfile->m_HAL->bot_model = nullptr;
	HAL_FreeSwap(pBotProfile->m_HAL->swappable_keywords);
	pBotProfile->m_HAL->swappable_keywords = nullptr;
}