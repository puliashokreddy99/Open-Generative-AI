#include <iostream>
#include <string>
#include <vector>
#include <map>

using namespace std;

class Arjun {
public:

    // 01. Permanent Character Identity
    const string characterID = "ARJUN_027";
    const string name = "Arjun";
    const int age = 16;
    const int rollNumber = 27;
    const string schoolClass = "10th";
    const string gender = "Male";

    // 02. Art Style
    const string artStyle =
        "Detailed cinematic 2D Japanese anime";

    // 03. Facial Identity - LOCKED
    struct FacialFeatures {
        string faceShape = "Oval, defined jawline";
        string skinTone = "Natural warm brown";
        string skinTexture = "Subtle teenage acne";
        string eyes = "Dark brown almond-shaped eyes";
        string eyebrows = "Thick dark eyebrows";
        string nose = "Straight medium-sized nose";
        string lips = "Natural medium-thin lips";
        string facialHair = "Faint teenage moustache";
        string glasses = "Round black thin-frame glasses";
        string defaultExpression = "Neutral and observant";
    };

    const FacialFeatures face{};

    // 04. Hairstyle - LOCKED
    struct Hairstyle {
        string color = "Natural black";
        string texture = "Thick and wavy";
        string length = "Medium";
        string volume = "High";
        string style = "Messy layered middle-parted hair";
        string highlights = "Subtle warm brown highlights";
    };

    const Hairstyle hair{};

    // 05. Body Structure
    struct Body {
        string build = "Lean teenage physique";
        string shoulders = "Moderately broad";
        string posture = "Relaxed";
        string proportions = "Natural teenage anatomy";
    };

    const Body body{};

    // 06. Personality
    const vector<string> personality = {
        "Curious",
        "Mischievous",
        "Witty",
        "Observant",
        "Creative",
        "Slightly lazy",
        "Emotionally sensitive",
        "Passionate about cinema",
        "Passionate about drawing"
    };

    // 07. Costume Structure
    struct Costume {
        string top;
        string bottom;
        string footwear;
        string accessories;
    };

    const map<string, Costume> costumes = {

        {"School", {
            "White short-sleeved button-up shirt",
            "Dark navy blue trousers",
            "White sneakers",
            "Navy tie, school badge, black belt, watch"
        }},

        {"PT", {
            "White polo shirt with blue sleeves",
            "Unspecified",
            "Unspecified",
            "School badge"
        }},

        {"Casual_TShirt", {
            "Maroon round-neck T-shirt",
            "Unspecified",
            "Unspecified",
            "Round black glasses"
        }},

        {"Casual_Checked", {
            "Dark blue and brown checked shirt",
            "Unspecified",
            "Unspecified",
            "Round black glasses"
        }},

        {"Winter", {
            "Navy sweater with horizontal stripes",
            "Unspecified",
            "Unspecified",
            "White collared shirt underneath"
        }}
    };

    // 08. Facial Expressions
    const vector<string> expressions = {
        "Neutral",
        "Slight Smile",
        "Laughing",
        "Proud",
        "Serious",
        "Angry",
        "Surprised",
        "Thinking",
        "Tired",
        "Bored",
        "Excited",
        "Embarrassed"
    };

    // 09. Character Viewing Angles
    const vector<string> viewingAngles = {
        "Front",
        "Three-quarter front",
        "Side profile",
        "Three-quarter back",
        "Back"
    };

    // 10. Key Props
    const vector<string> props = {
        "Sketchbook",
        "Vintage camera",
        "School books",
        "Blue pen",
        "Orange pencil",
        "Black analog wristwatch",
        "Olive brown school backpack"
    };

    // 11. Approximate Colour Palette
    const map<string, string> colorPalette = {
        {"Hair",       "#211F1E"},
        {"Eyes",       "#492C19"},
        {"Skin",       "#EBA779"},
        {"Shirt",      "#EDE3DF"},
        {"Pants",      "#202940"},
        {"Tie",        "#202940"},
        {"AccentBlue", "#687C94"},
        {"SchoolBag",  "#625B42"}
    };

    // 12. Character Consistency Rules
    const vector<string> consistencyRules = {
        "Never change facial identity",
        "Never change face shape",
        "Maintain original hairstyle",
        "Maintain natural brown skin tone",
        "Maintain round black glasses",
        "Maintain teenage body proportions",
        "Maintain consistent costume within each scene",
        "Maintain original 2D anime art style",
        "Expressions must not alter facial identity",
        "Avoid unnecessary character redesign"
    };

    // 13. Changeable Scene Properties
    string currentCostume = "School";
    string currentExpression = "Neutral";
    string currentPose = "Standing";
    string currentAngle = "Front";
    string currentLocation = "School";
    string currentLighting = "Natural daylight";

    // 14. Scene Configuration
    bool setScene(
        const string& costume,
        const string& expression,
        const string& pose,
        const string& angle,
        const string& location,
        const string& lighting
    ) {
        if (costumes.count(costume) == 0)
            return false;

        bool validExpression = false;

        for (const auto& item : expressions) {
            if (item == expression)
                validExpression = true;
        }

        if (!validExpression)
            return false;

        bool validAngle = false;

        for (const auto& item : viewingAngles) {
            if (item == angle)
                validAngle = true;
        }

        if (!validAngle)
            return false;

        currentCostume = costume;
        currentExpression = expression;
        currentPose = pose;
        currentAngle = angle;
        currentLocation = location;
        currentLighting = lighting;

        return true;
    }

    // 15. Display Character Configuration
    void displayCharacter() const {
        cout << "Character ID: " << characterID << endl;
        cout << "Name: " << name << endl;
        cout << "Age: " << age << endl;
        cout << "Class: " << schoolClass << endl;
        cout << "Roll Number: " << rollNumber << endl;
        cout << "Art Style: " << artStyle << endl;
        cout << "Face: " << face.faceShape << endl;
        cout << "Skin: " << face.skinTone << endl;
        cout << "Eyes: " << face.eyes << endl;
        cout << "Glasses: " << face.glasses << endl;
        cout << "Hair: " << hair.style << endl;
        cout << "Costume: " << currentCostume << endl;
        cout << "Expression: " << currentExpression << endl;
        cout << "Pose: " << currentPose << endl;
        cout << "Angle: " << currentAngle << endl;
        cout << "Location: " << currentLocation << endl;
        cout << "Lighting: " << currentLighting << endl;

        const Costume& outfit = costumes.at(currentCostume);

        cout << "Top: " << outfit.top << endl;
        cout << "Bottom: " << outfit.bottom << endl;
        cout << "Footwear: " << outfit.footwear << endl;
        cout << "Accessories: " << outfit.accessories << endl;
    }
};

int main() {

    Arjun hero;

    if (hero.setScene(
        "School",
        "Embarrassed",
        "Walking behind heroine",
        "Three-quarter front",
        "School playground",
        "Warm evening sunlight"
    )) {
        hero.displayCharacter();
    } else {
        cerr << "Invalid scene configuration." << endl;
        return 1;
    }

    return 0;
}
