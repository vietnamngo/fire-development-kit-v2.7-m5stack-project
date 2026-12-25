// ─────────────────────────────────────────────────────────────
//  YOUR SETTINGS. This is the only file you need for videos,
//  photos and ads. Keep the quote marks and commas.
// ─────────────────────────────────────────────────────────────
window.SITE = {

  // Paste a YouTube link, or the name of a file you put in the videos folder
  // (for example "videos/cookies.mp4"). Leave "" until you have one.
  videos: {
    "cookies": "",
    "banana-bread": ""
  },

  // Your own photos replace the drawings. Put the photo in the images folder,
  // then add a line here:  "drawing name": "your photo file"
  photos: {
    // "cookies": "cookies.jpg",
    // "cookies-1": "cookies-step-1.jpg",
    // "banana-bread": "banana-bread.jpg",
    // "banana-bread-1": "banana-bread-step-1.jpg",
  },

  // Shown on the About page. Ad networks like to see a way to reach you.
  contactEmail: "",

  ads: {
    // From your Google AdSense account, once Google approves the site.
    client: "",            // looks like "ca-pub-1234567890123456"
    slots: {               // the number of each ad unit you create
      top: "",
      middle: "",
      bottom: ""
    },
    // true shows dashed boxes where ads will go. They disappear on their own
    // once "client" is filled in. Set to false to go live without ads.
    showPlaceholders: true
  }
};
