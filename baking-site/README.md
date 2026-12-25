# Mike’s Favorite Sweets

A website that teaches basic cookies and banana bread, with room for videos,
photos and ads. It is plain HTML: open `index.html` in a browser to see it.

## Add your videos

Upload to YouTube, then paste the link into `config.js` under `videos`.
You can also put an `.mp4` in the `videos` folder and use `"videos/cookies.mp4"`.

## Swap the drawings for your photos

Put the photo in `images`, then name it in `config.js` under `photos`.
The names are `hero`, `cookies`, `banana-bread`, `cookies-1` to `cookies-8`, and
`banana-bread-1` to `banana-bread-7`. Wide photos (3:2) about 1200 pixels across
work well for steps. Only use photos you took or have the right to use.

## Put it online

1. Buy a domain name.
2. Upload this whole folder to a static host such as Netlify or Cloudflare
   Pages, and connect the domain. Check that the host's plan allows ads.

## Turn on ads

1. Before applying: add your videos and photos, fill in `contactEmail`, and
   set `showPlaceholders` to `false`. More recipes will help your chances.
2. Apply at <https://adsense.google.com> with your domain. Google gives you a
   verification tag: paste it inside `<head>` of every page.
3. Once approved, put your `ca-pub-…` number in `config.js` under `client`,
   and the numbers of three ad units under `slots`.
4. Google gives you one line for a file called `ads.txt`. Save it in this folder.
5. If you have visitors from Europe or the UK, turn on Google's consent message
   in AdSense under "Privacy & messaging".

Never click your own ads: Google closes accounts for that.

`privacy.html` is a starting draft. Read it and make sure it is true for you.

## Good to know

- To rename the site, replace "Mike’s Favorite Sweets" in the `.html` files.
- For Google recipe results, add an `"image"` line with the full web address of
  a real photo to the recipe data near the top of each recipe page.
- Bake both recipes yourself before publishing them.
